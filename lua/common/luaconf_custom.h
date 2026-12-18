// Rename main in lua.c with lua_main
// Remove get_prompt in lua.c
// Rename pushline to luaos_pushline in lua.c

#ifndef WLUA_CONF
#define WLUA_CONF

#include <limits.h>
#include <stdint.h>

#define LUA_OS_VER "beta 0.1"

/*
 * (Lua-RTOS) Estimated bytes of host-task C stack consumed per
 * increment of the Lua C-call counter, by kind of call chain.
 *
 *   - One nested C-call level (ccall -> luaD_precall -> luaV_execute, or
 *     a C function body): cheap.
 *   - One nested-coroutine level (lua_resume -> resume -> luaV_execute,
 *     each with a jmp_buf): expensive — measured on Xtensa at ~1172
 *     bytes/level marginal plus ~1.8 KB of base frames and ~1 KB of
 *     task/pthread overhead (coroutine.lua sieve: 22 levels ~ 27.6 KB,
 *     the C-stack crash at the top of PLAN.md). Rounded up so that
 *     (stack - base - overhead) / LEVEL stays inside the real stack,
 *     with the derived limits coming out as: 10240 -> 6, 40960 -> 26.
 *
 * A thread's C-call limit is set from the real host task stack size with
 * the divisor matching what that thread hosts:
 *   - Lua threads (thread.start/thread.create) and callback threads
 *     (dispatcher tasks) can host resume chains: the resume divisor.
 *   - The interpreter main state hosts the parser and plain C nesting:
 *     the plain divisor (and at the default 40960-byte interpreter stack
 *     the result caps at the compiled-in 200, so nothing changes there).
 *
 * Both are overridable on the compiler command line.
 */
#if !defined(LUA_CSTACK_BYTES_PER_LEVEL)
#define LUA_CSTACK_BYTES_PER_LEVEL          200
#endif
#if !defined(LUA_CSTACK_BYTES_PER_RESUME_LEVEL)
#define LUA_CSTACK_BYTES_PER_RESUME_LEVEL   1536
#endif
	
#if CONFIG_LUA_RTOS_LUA_USE_LOCKS && !CONFIG_LUA_RTOS_LUA_USE_JIT_BYTECODE_OPTIMIZER
	void LuaLock(lua_State *L);
	void LuaUnlock(lua_State *L);
	int  LuaSuspendVM(lua_State *L);
	void LuaResumeVM(lua_State *L, int depth);
	int  LuaLockOwnedByTask(void *task);
	void LuaUnlockNoState(void);

	/*
	 * Raw VM-mutex access for non-Lua contexts that must serialise
	 * with the VM but must NOT touch any lua_State's vm_lock_depth — a
	 * depth change from the wrong task corrupts the LuaSuspendVM accounting
	 * for a state other threads believe they hold. Pair the take with a
	 * LuaUnlockNoState() release, exactly.
	 * LuaTryLockRaw returns 1 on success, 0 on timeout/before init.
	 * LuaVMActive is 1 only while a VM is open and not in its shutdown
	 * dead zone (see LuaLockInit/LuaVMInactive in lua_adds.inc).
	 */
	int  LuaTryLockRaw(int ms);
	int  LuaVMActive(void);
	void LuaVMInactive(void);

	#undef  lua_lock
	#define lua_lock(L)          LuaLock(L)
	#undef  lua_unlock
	#define lua_unlock(L)        LuaUnlock(L)
	#define luai_threadyield(L) {lua_unlock(L); lua_lock(L);}
#else
	#undef  lua_lock
	#define lua_lock(L)
	#undef  lua_unlock
	#define lua_unlock(L)
	#define luai_threadyield(L)
	#define LuaSuspendVM(L)   (0)
	#define LuaResumeVM(L,d)  ((void)0)
	#define LuaLockOwnedByTask(t)   (0)
	#define LuaUnlockNoState()      ((void)0)
	/* No VM lock in this build: the malloc-failure GC hook silently
	 * disables itself instead of entering the VM unlocked. */
	#define LuaTryLockRaw(ms)       (0)
	#define LuaVMActive()           (0)
	#define LuaVMInactive()         ((void)0)
#endif

#undef  LUA_PROMPT
#define LUA_PROMPT		"> "

#undef  LUA_PROMPT2
#define LUA_PROMPT2		">> "

#undef  LUA_MAXINPUT
#define LUA_MAXINPUT 256

#undef  LUA_ROOT
#define LUA_ROOT	"/"

#undef  LUA_LDIR
#define LUA_LDIR	LUA_ROOT "lib/share/lua/"

#undef  LUA_CDIR
#define LUA_CDIR	LUA_ROOT "lib/lua/"

#undef  LUA_COPYRIGHT
#define LUA_COPYRIGHT	"Lua RTOS " LUA_OS_VER " powered by " LUA_RELEASE 

/*
 * (Lua-RTOS) See the exception-mechanism note in notes/design-flaws.md:
 * the stale Lua 5.4-convention LUAI_THROW/LUAI_TRY/luai_jmpbuf overrides
 * that lived here are gone. They were dead for every consumer (the Lua
 * core's ldo.c carries its own Xtensa windowed-ABI trampoline and selects
 * among its branches internally; nothing below lua/src uses these
 * macros), but a future include-order or toolchain change that surfaced
 * the 3-arg LUAI_TRY to the 4-arg core would have compiled into a silent
 * arity trap — exactly the "which one is real?" regression the audit
 * recorded.
 */

#undef LUA_TMPNAMBUFSIZE
#define LUA_TMPNAMBUFSIZE	32

#if !defined(LUA_TMPNAMTEMPLATE)
#define LUA_TMPNAMTEMPLATE	"/tmp/lua_XXXXXX"
#endif

#define lua_tmpnam(b,e) { \
        strcpy(b, LUA_TMPNAMTEMPLATE); \
        e = mkstemp(b); \
        if (e != -1) close(e); \
        e = (e == -1); }

#undef  lua_readline
#define lua_readline(L,b,p)     ((void)L, (linenoise(b, p)) != -1)

#define lua_saveline(L,idx)     { (void)L; (void)idx; }
#define lua_freeline(L,b)       { (void)L; (void)b; }


#ifdef liolib_c
#undef liolib_c
#include "liolib_adds.inc"
#endif

#ifdef loslib_c
#undef loslib_c
#include "loslib_adds.inc"
#endif

#ifdef lua_c
#undef lua_c
static int  report (lua_State *L, int status);
static void l_message (const char *pname, const char *msg);
static int  runargs (lua_State *L, char **argv, int n);
static void print_version (void);
#if LUA_USE_ROTABLE
void doREPL (lua_State *L);
#else
static void doREPL (lua_State *L);
#endif
static void print_usage (const char *badoption);
static int  collectargs (char **argv, int *first);
static void createargtable (lua_State *L, char **argv, int argc, int script);

#include "lauxlib.h"
#include "lualib.h"
#include "modules.h"

#include "lua_adds.inc"

#endif
			
#endif
