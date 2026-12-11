#ifndef COMPAT_H
#define COMPAT_H

#include "lua.h"
#include "lauxlib.h"
#include <sys/socket.h>

/* ESP-IDF's lwIP port defines the EAI_* codes in lwip/netdb.h but provides
 * no gai_strerror(); the implementation lives in the project's compat
 * component (compat/gai_strerror.c). Declare it so luasocket sources
 * compile without the missing-prototype error. */
const char *gai_strerror (int ecode);

/* lwip/netdb.h does not declare the resolver helpers luasocket uses, and
 * neither of these two EAI codes. Implementations live in the compat
 * component (compat/gethostbyaddr.c, compat/gai_strerror.c). */
const char *hstrerror (int herr);
struct hostent;
struct hostent *gethostbyaddr (const void *addr, socklen_t len, int type);

#ifndef EAI_OVERFLOW
#define EAI_OVERFLOW 205
#endif
#ifndef EAI_SYSTEM
#define EAI_SYSTEM 206
#endif

#if LUA_VERSION_NUM==501
void luaL_setfuncs (lua_State *L, const luaL_Reg *l, int nup);
#endif

#endif
