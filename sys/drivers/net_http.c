/*
 * Copyright (C) 2015 - 2020, IBEROXARXA SERVICIOS INTEGRALES, S.L.
 * Copyright (C) 2015 - 2020, Jaume Olivé Petrus (jolive@whitecatboard.org)
 *
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 *
 *     * Redistributions of source code must retain the above copyright
 *       notice, this list of conditions and the following disclaimer.
 *     * Redistributions in binary form must reproduce the above copyright
 *       notice, this list of conditions and the following disclaimer in the
 *       documentation and/or other materials provided with the distribution.
 *     * Neither the name of the <organization> nor the
 *       names of its contributors may be used to endorse or promote products
 *       derived from this software without specific prior written permission.
 *     * The WHITECAT logotype cannot be changed, you can remove it, but you
 *       cannot change it in any way. The WHITECAT logotype is:
 *
 *          /\       /\
 *         /  \_____/  \
 *        /_____________\
 *        W H I T E C A T
 *
 *     * Redistributions in binary form must retain all copyright notices printed
 *       to any local or remote output device. This include any reference to
 *       Lua RTOS, whitecatboard.org, Lua, and other copyright notices that may
 *       appear in the future.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 * Lua RTOS, network http client
 *
 */

#include <stddef.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>

#include <sys/syslog.h>

#include <drivers/net.h>
#include <drivers/net_http.h>

#define HTTP_CLIENT_GET "GET %s HTTP/1.1\r\nHost: %s:%s \r\n\r\n"
#define HTTP_CLIENT_GET_SIZE (strlen(HTTP_CLIENT_GET) - (3 * 2))

static int net_http_read_line(net_http_client_t *client, char *buffer, size_t len) {
    size_t size = 0;
    char c;

    while ((len > 0) && (SSL_read(client->ssl, &c, 1) > 0)) {
        *buffer++ = c;
        len--;
        size++;

        if (c == '\n') {
            break;
        }
    }

    *buffer = 0x00;

    if (size >= 2) {
        // Buffer must end by \r\n
        buffer--;
        buffer--;

        if (strcmp(buffer,"\r\n") == 0) {
            // Remove \r\n
            *buffer = 0x00;

            size = size - 2;

            return (size == 0?-1:size);
        } else {
            // Error
            return -2;
        }
    } else if (size == 1) {
        // Error
        return -2;
    } else {
        return 0;
    }
}

static int net_http_read_chunk(net_http_client_t *client, uint8_t *buffer, size_t len) {
    return SSL_read(client->ssl, buffer, len);
}

// The connect timeout (Kconfig): the old connect() blocked forever on a
// dead route, with only the receive timeout set. Each candidate address
// gets a non-blocking connect plus a bounded select.
static int net_http_connect(int socket, const struct sockaddr *addr, socklen_t addrlen) {
    int flags = fcntl(socket, F_GETFL, 0);
    if (flags < 0) return 0;
    if (fcntl(socket, F_SETFL, flags | O_NONBLOCK) < 0) return 0;

    int rc = connect(socket, addr, addrlen);
    if (rc < 0 && errno != EINPROGRESS) return 0;
    if (rc == 0) goto restored;

    struct timeval to = {
        .tv_sec = CONFIG_LUA_RTOS_HTTP_CONNECT_TIMEOUT_MS / 1000,
        .tv_usec = (CONFIG_LUA_RTOS_HTTP_CONNECT_TIMEOUT_MS % 1000) * 1000,
    };
    fd_set wfds;
    FD_ZERO(&wfds);
    FD_SET(socket, &wfds);

    if (select(socket + 1, NULL, &wfds, NULL, &to) <= 0) return 0;

    int val = 0;
    socklen_t vlen = sizeof(val);
    if (getsockopt(socket, SOL_SOCKET, SO_ERROR, &val, &vlen) < 0 || val != 0) return 0;

restored:
    // Back to blocking mode for the rest of the session
    fcntl(socket, F_SETFL, flags);

    return 1;
}

driver_error_t *net_http_create_client(const char *server, const char *port, net_http_client_t *client) {
    struct addrinfo hints;
    struct addrinfo *result, *rp;
    int connected = 0;

    // Obtain address matching host/port
    memset(&hints, 0, sizeof(struct addrinfo));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = 0;
    hints.ai_protocol = 0;

    if (getaddrinfo(server, port, &hints, &result) != 0) {
        return driver_error(NET_DRIVER, NET_ERR_NAME_CANNOT_BE_RESOLVED,NULL);
    }

    // Try each address until we successfully connect
    for (rp = result; rp != NULL; rp = rp->ai_next) {
        if ((client->socket = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol)) < 0) {
            continue;
        }

        if (net_http_connect(client->socket, rp->ai_addr, rp->ai_addrlen)) {
            connected = 1;
            break;
        }

        close(client->socket);
    }
    freeaddrinfo(result);

    if (!connected) {
        net_http_destroy_client(client);

        return driver_error(NET_DRIVER, NET_ERR_NAME_CANNOT_CONNECT,NULL);
    }

    struct timeval timeout;
    timeout.tv_sec = 10;
    timeout.tv_usec = 0;
    setsockopt(client->socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));

    client->ctx = SSL_CTX_new(TLSv1_1_client_method());
    if (!client->ctx) {
        net_http_destroy_client(client);

        return driver_error(NET_DRIVER, NET_ERR_CANNOT_CREATE_SSL,"context");
    }

    client->ssl = SSL_new(client->ctx);
    if (!client->ssl) {
        net_http_destroy_client(client);

        return driver_error(NET_DRIVER, NET_ERR_CANNOT_CREATE_SSL,"session");
    }

    SSL_set_fd(client->ssl, client->socket);

    if (!SSL_connect(client->ssl)) {
        net_http_destroy_client(client);

        return driver_error(NET_DRIVER, NET_ERR_CANNOT_CONNECT_SSL,NULL);
    }

    client->host = server;
    client->port = port;

    return NULL;
}

driver_error_t *net_http_destroy_client(net_http_client_t *client) {
    if (client->ssl) {
        SSL_shutdown(client->ssl);
        SSL_free(client->ssl);

        client->ssl = NULL;
    }

    if (client->socket >= 0) {
        close(client->socket);

        client->socket = -1;
    }

    if (client->ctx) {
        SSL_CTX_free(client->ctx);

        client->ctx = NULL;
    }

    return NULL;
}

driver_error_t *net_http_get(net_http_client_t *client, const char *resource, const char *expected_content_type, net_http_response_t *response) {
    char *http_request;
    char http_response[2048];
    char *protocol;
    char *version;
    char *code;
    char *header;
    char *content_type;
    char *content_length;
    int size;

    // Allocate space for buffer
    http_request = calloc(1, HTTP_CLIENT_GET_SIZE + strlen(resource) + strlen(client->host) + strlen(client->port) + 1);
    if (!http_request) {
        return driver_error(NET_DRIVER, NET_ERR_NOT_ENOUGH_MEMORY, NULL);
    }

    // Send
    sprintf(http_request, HTTP_CLIENT_GET, resource, client->host, client->port);
    if (SSL_write(client->ssl, http_request, strlen(http_request)) <= 0) {
        free(http_request);
        return driver_error(NET_DRIVER, NET_ERR_CANNOT_CONNECT_SSL, "write failed");
    }

    free(http_request);

    // Read
    if (net_http_read_line(client, http_response, sizeof(http_response)) <= 0) {
        // Not a success: without this the caller reads NULL as success with
        // response->code never set
        return driver_error(NET_DRIVER, NET_ERR_INVALID_RESPONSE, "no response line");
    }

    protocol = strtok(http_response, "/");
    if (strcmp(protocol,"HTTP") != 0) {
        return driver_error(NET_DRIVER, NET_ERR_INVALID_RESPONSE, "not HTTP protocol");
    }

    version = strtok(NULL, " ");
    (void)(version);

    code = strtok(NULL, " ");
    if (!code) {
        return driver_error(NET_DRIVER, NET_ERR_INVALID_RESPONSE, "missing status code");
    }

    response->code = atoi(code);

    if (response->code == 200) {
        for(;;) {
            size = net_http_read_line(client, http_response, sizeof(http_response));
            if (size == -2) {
                // Error
                return driver_error(NET_DRIVER, NET_ERR_INVALID_RESPONSE, "http response");
            } else if (size == -1){
                // End headers
                break;
            } else if (size == 0) {
                // Error
                return driver_error(NET_DRIVER, NET_ERR_INVALID_RESPONSE, "http response");
            } else {
                // Header
                header = strtok(http_response, ":");
                if (strcmp(header,"Server") == 0) {
                } else if (strcmp(header,"Date") == 0) {
                } else if (strcmp(header,"Content-Type") == 0) {
                    content_type = strtok(NULL, "");
                    content_type++;
                    if (0!=expected_content_type && strcmp(content_type, expected_content_type) != 0) {
                        // check for something trailing, e.g. ;charset=UTF-8
                        if (strlen(expected_content_type) < strlen(content_type) &&
                                content_type[strlen(expected_content_type)] == ';' &&
                                strncmp(content_type, expected_content_type, strlen(expected_content_type)) == 0)
                        {
                            //content type matches, ignore anything trailing
                        }
                        else {
                            char errbuf[250];
                            snprintf(errbuf, sizeof(errbuf), "Content-Type is '%s', expected '%s'", content_type, expected_content_type);
                            return driver_error(NET_DRIVER, NET_ERR_INVALID_CONTENT, errbuf);
                        }
                    }
                } else if (strcmp(header,"Content-Length") == 0) {
                    content_length = strtok(NULL, "");
                    content_length++;
                    int cl = atoi(content_length);
                    response->size = (cl > 0) ? (uint32_t)cl : 0;
                } else if (strcmp(header,"Connection") == 0) {
                } else if (strcmp(header,"X-Powered-By") == 0) {
                } else if (strcmp(header,"Content-Description") == 0) {
                } else if (strcmp(header,"Content-Disposition") == 0) {
                } else if (strcmp(header,"Expires") == 0) {
                } else if (strcmp(header,"Pragma") == 0) {
                }
            }
        }

        response->client = client;
    }

    return NULL;
}

driver_error_t *net_http_read_response(net_http_response_t *response, uint8_t *buffer, size_t size) {
    response->len = 0;

    if (response->size > 0) {
        int readed = net_http_read_chunk(response->client, buffer, (response->size > size)?size:response->size);
        if (readed <= 0) {
            // A failed chunk read must reach the caller: response->size
            // would stay undecremented, giving the Lua layer an infinite
            // read loop over a dead connection. readed == 0 means the peer
            // closed the connection with bytes still owed (a complete
            // transfer decrements size to 0 before this ever runs).
            response->len = readed;
            return driver_error(NET_DRIVER, NET_ERR_INVALID_RESPONSE, "connection lost while reading response");
        }

        response->size = response->size - readed;
        response->len = readed;
    }

    return NULL;
}
