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
 * Lua RTOS, lua.c additions
 *
 */

#include "pthread.h"
#include "linenoise.h"
#include "shell.h"
#include "cache.h"
#include "luaconf.h"

#include <limits.h>

#include <unistd.h>
#include <sys/status.h>
#include <sys/debug.h>

static int dofile (lua_State *L, const char *name);

extern void luaos_register_io_adds (lua_State *L);
extern void luaos_register_os_adds (lua_State *L);
extern void luaos_open_modules (lua_State *L);

extern int threadInited;

#if CONFIG_LUA_RTOS_LUA_USE_LOCKS && !CONFIG_LUA_RTOS_LUA_USE_JIT_BYTECODE_OPTIMIZER
#include <pthread.h>

pthread_mutex_t lua_mutex = PTHREAD_MUTEX_INITIALIZER;

void LuaLockInit(lua_State *L) {
    pthread_mutexattr_t attr;

    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);

    pthread_mutex_init(&lua_mutex, &attr);
}

void LuaLock(lua_State *L) {
    pthread_mutex_lock(&lua_mutex);
}

void LuaUnlock(lua_State *L) {
    pthread_mutex_unlock(&lua_mutex);
}
#else
#define LuaLockInit(L)
#define LuaLock(L)
#define LuaUnlock(L)
#endif

static void get_prompt (lua_State *L, int firstline, char *path) {
  lua_getglobal(L, firstline ? "_PROMPT" : "_PROMPT2");
  char *p = (char *)lua_tostring(L, -1);

  if (p == NULL) {
      if (firstline) {
          if (getcwd(path, PATH_MAX + 10)) {
              path = strncat(path, " ", PATH_MAX + 10);
              path = strncat(path, LUA_PROMPT, PATH_MAX + 10);
          }
      } else {

		  strncpy(path, LUA_PROMPT2, PATH_MAX + 10);
      }
  } else {
      strncpy(path, p, PATH_MAX + 10);
  }
}

static int luaos_pushline (lua_State *L, int firstline) {
  char buffer[LUA_MAXINPUT];
  char prmt[PATH_MAX + 21];

  char *b = buffer;
  size_t l;

  get_prompt(L, firstline, prmt);

  int readstatus = lua_readline(L, b, prmt);

  if (readstatus == 0)
    return 0;  /* no input (prompt will be popped by caller) */

  if (status_get(STATUS_LUA_SHELL)) {
	  lua_shell(L, buffer);
  }

  lua_pop(L, 1);  /* remove prompt */
  l = strlen(b);
  if (l > 0 && b[l-1] == '\n')  /* line ends with newline? */
    b[--l] = '\0';  /* remove it */
  if (firstline && b[0] == '=')  /* for compatibility with 5.2, ... */
    lua_pushfstring(L, "return %s", b + 1);  /* change '=' to 'return' */
  else
    lua_pushlstring(L, b, l);

  lua_freeline(L, b);

  return 1;
}

// Execute system.lua and autorun.lua at boot time
static void luaos_boot_scripts(lua_State *L) {
    int  system, autorun;
    FILE *fp;
    int i;

    const char *system_order[2];
    const char *autorun_order[2];

    system_order[0] = "/system.lua";
    system_order[1] = NULL;

#ifdef RUN_LUA_TESTS
    chdir("/tests");
    autorun_order[0] = "/tests/test.lua";
#else
    autorun_order[0] = "/autorun.lua";
#endif

    autorun_order[1] = NULL;

    printf("\n");

    // Ecexute system script
    system = -1;
    for(i = 0; i < sizeof(system_order) / sizeof(*system_order); i++) {
        if (system_order[i]) {
            if ((fp = fopen(system_order[i], "r" ))) {
                fclose(fp);
                system = i;
                break;
            }
        }
    }

    if (system >=0) {
        printf("Executing %s ...\n", system_order[system]);
        dofile(L, system_order[system]);
    }

    // Ecexute autorun script
    autorun = -1;
    for(i = 0; i < sizeof(autorun_order) / sizeof(*autorun_order); i++) {
        if (autorun_order[i]) {
            if ((fp = fopen(autorun_order[i], "r" ))) {
                fclose(fp);
                autorun = i;
                break;
            }
        }
    }

    if (autorun >=0) {
        printf("Executing %s ...\n", autorun_order[autorun]);
        dofile(L, autorun_order[autorun]);
    }

    printf("\n");
}

// LuaOS version of pmain
//
// Changes from original source are:
//
// * LuaOS always starts in interactive mode, removed unnecessary code
// * Run system.lua before executing the interpreter (in same state)
// * Run autorun.lua before executing the interpreter (in same state)
static int luaos_pmain (lua_State *L) {
  status_set(STATUS_LUA_RUNNING, 0x00000000);

  /* Store state, register SIGINT handler, and install the combined yield /
   * interrupt hook.  The hook yields to the FreeRTOS scheduler every
   * LUA_YIELD_COUNT instructions (preventing TWDT starvation of idle tasks),
   * feeds the Lua task's own TWDT subscription, and raises "interrupted!"
   * when Ctrl-C sets g_sigint_received or "execution timeout" when a script
   * runs longer than CONFIG_LUA_RTOS_LUA_EXECUTION_TIMEOUT seconds. */
  g_L = L;
  _pthread_signal(SIGINT, lua_sigint_handler);
  lua_sethook(L, vm_hook, LUA_MASKCOUNT, LUA_YIELD_COUNT);

  /* Register the Lua interpreter task with the Task Watchdog Timer so that
   * a C-level hang (hook stops firing) is caught within the WDT timeout
   * even if the idle task on this CPU is also starved.  Ignore the return
   * value: on restart the task may already be subscribed. */
  esp_task_wdt_add(NULL);

#if LUA_USE_ROTABLE && CONFIG_LUA_RTOS_LUA_USE_ROTABLE_CACHE && !CONFIG_LUA_RTOS_LUA_USE_JIT_BYTECODE_OPTIMIZER
    rotable_cache_init();
#endif

  debug_free_mem_begin(luaL_openlibs);
  luaL_openlibs(L);  /* open standard libraries */
  debug_free_mem_end(luaL_openlibs, NULL);

  luaos_register_io_adds(L);  /* add io.receive, io.send, io.attributes */
  luaos_register_os_adds(L);  /* add os.ls, os.cd, os.df, os.format, etc. */
  luaos_open_modules(L);      /* materialise rotable modules as Lua globals */

  print_version();

  if (!status_get(STATUS_LUA_ABORT_BOOT_SCRIPTS)) {
	  luaos_boot_scripts(L);
  } else {
	  printf("Lua RTOS-boot-scripts-aborted-ESP32\r\n");
  }

  status_set(STATUS_LUA_INTERPRETER, 0x00000000);

  for(;;)
      doREPL(L);  /* do read-eval-print loop */

  lua_pushboolean(L, 1);  /* signal no errors */
  return 1;
}

// LuaOS version of lua_main
//
// Changes from original source are:
//
// * Create a global reference to Lua state for further access outside Lua
// * Call to LuaOS version of pmain
int luaos_main (void) {
  int status, result;

  LuaLockInit(NULL);

  debug_free_mem_begin(luaL_newstate);
  lua_State *L = luaL_newstate();  /* create state */
  debug_free_mem_end(luaL_newstate, NULL);
  if (L == NULL) {
    l_message("lua", "cannot create state: not enough memory");
    return EXIT_FAILURE;
  }

  //WHITECAT BEGIN
  uxSetLuaState(L);
  //WHITECAT END

  lua_pushcfunction(L, &luaos_pmain);  /* to call 'pmain' in protected mode */
  status = lua_pcall(L, 0, 1, 0);  /* do the call */

  result = lua_toboolean(L, -1);  /* get result */
  report(L, status);

  lua_close(L);

  return (result && status == LUA_OK) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/* --------------------------------------------------------------------------
 * Linker pull for the cjson module registry.
 *
 * The Lua module registry works by collecting every .lua_libs1 fragment in
 * the final link (KEEP in the generated flash sections script) and iterating
 * them from the lua_libs1 anchor at startup (luaos_open_modules). A KEEP
 * cannot rescue an archive member that nothing pulls, and nothing else
 * references luaopen_cjson: the registration entry is data, not a code
 * reference, so lua_cjson.c.o would be skipped entirely and the cjson module
 * would silently vanish from the firmware. Take the address of luaopen_cjson
 * from this (always linked) translation unit to force the pull.
 * -------------------------------------------------------------------------- */
#if CONFIG_LUA_RTOS_LUA_USE_CJSON
extern int luaopen_cjson (lua_State *L);
/* Externally visible (not static): the optimizer would otherwise fold the
 * unused static pointer away, removing the reference that pulls in the
 * member. */
const void *const keep_luaopen_cjson __attribute__((used, unused)) =
    (const void *)luaopen_cjson;
#endif

/* --------------------------------------------------------------------------
 * Linker pull for the luasocket module registry.
 *
 * Same archive-member pull problem as cjson above: MODULE_REGISTER_RAM
 * (SOCKET, __socket, ...) in luasocket.c only contributes data to the
 * collected .lua_libs1 section, and nothing references
 * luaopen_socket_core, so the member would be skipped unless something
 * takes its address from an always-linked translation unit.
 * -------------------------------------------------------------------------- */
#if CONFIG_LUA_RTOS_LUA_USE_SOCKET
extern int luaopen_socket_core (lua_State *L);
const void *const keep_luaopen_socket_core __attribute__((used, unused)) =
    (const void *)luaopen_socket_core;
#endif

/* --------------------------------------------------------------------------
 * Linker pull for the mime module registry.
 *
 * Same archive-member pull problem as cjson/socket above: the
 * MODULE_REGISTER_RAM(MIME, mime, ...) entry in mime.c only contributes
 * data to the collected .lua_libs1 section and nothing references
 * luaopen_mime_core, so the member would be skipped without this reference.
 * -------------------------------------------------------------------------- */
#if CONFIG_LUA_RTOS_LUA_USE_MIME
extern int luaopen_mime_core (lua_State *L);
const void *const keep_luaopen_mime_core __attribute__((used, unused)) =
    (const void *)luaopen_mime_core;
#endif
