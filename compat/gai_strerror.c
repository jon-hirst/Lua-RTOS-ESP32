/*
 * gai_strerror() for ESP32 / lwIP.
 *
 * ESP-IDF's lwIP port does not provide gai_strerror() (see
 * idf.py's "gai_strerror() is not supported in IDF" hint). The luasocket
 * inet module needs it, so implement it here, mapping the EAI_* codes
 * defined in lwip/netdb.h (200-204) plus the errno-style fallbacks to
 * short descriptions.
 *
 * Copyright (C) 2026 Lua RTOS project.
 * License: same as the host project.
 */

#include <netdb.h>

/* lwip/netdb.h defines EAI_NONAME..EAI_FAMILY (200-204). The additional
 * codes are provided by lua/modules/luasocket/compat.h for the luasocket
 * build. */
#ifndef EAI_OVERFLOW
#define EAI_OVERFLOW 205
#endif
#ifndef EAI_SYSTEM
#define EAI_SYSTEM 206
#endif

const char *gai_strerror(int ecode) {
	switch (ecode) {
	case EAI_NONAME:
		return "Name or service not known";
	case EAI_SERVICE:
		return "Servname not supported for ai_socktype";
	case EAI_FAIL:
		return "Non-recoverable failure in name resolution";
	case EAI_MEMORY:
		return "Memory allocation failure";
	case EAI_FAMILY:
		return "Address family not supported";
#ifdef EAI_OVERFLOW
	case EAI_OVERFLOW:
		return "Argument buffer overflow";
#endif
#ifdef EAI_SYSTEM
	case EAI_SYSTEM:
		return "System error";
#endif
	case 0:
		return "Success";
	default:
		return "Unknown getaddrinfo error";
	}
}
