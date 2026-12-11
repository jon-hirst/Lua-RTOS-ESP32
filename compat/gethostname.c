/*
 * gethostname() for ESP32 / ESP-IDF.
 *
 * ESP-IDF does not provide gethostname(); the luasocket inet module needs
 * it (socket.gethostname()). Return the hostname configured on the first
 * esp_netif that has one, falling back to a static name.
 *
 * Copyright (C) 2026 Lua RTOS project.
 * License: same as the host project.
 */

#include <string.h>
#include <unistd.h>

#include <esp_netif.h>

int gethostname(char *name, size_t len) {
	esp_netif_t *netif;
	const char *hostname;

	if (!name || len == 0) {
		return -1;
	}

	netif = esp_netif_next(NULL);
	while (netif) {
		if (esp_netif_get_hostname(netif, &hostname) == ESP_OK && hostname && *hostname) {
			strncpy(name, hostname, len - 1);
			name[len - 1] = '\0';

			return 0;
		}

		netif = esp_netif_next(netif);
	}

	// No configured hostname: fall back to the ESP-IDF default
	strncpy(name, "esp32", len - 1);
	name[len - 1] = '\0';

	return 0;
}
