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
 * Lua RTOS, Lua thread module
 *
 */

#include "sdkconfig.h"

#if CONFIG_LUA_RTOS_LUA_USE_THREAD

#include "lua.h"
#include "lapi.h"
#include "lauxlib.h"
#include "lgc.h"
#include "lmem.h"
#include "ldo.h"
#include "thread.h"
#include "error.h"
#include "blocks.h"
#include "luaconf_custom.h"  /* LuaSuspendVM/LuaResumeVM */
#include <syslog.h>

#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <signal.h>
#include <errno.h>

#include <pthread.h>
#include "_pthread.h"
#include "freertos/adds.h"

#include <drivers/uart.h>
#include <sys/console.h>
#include <sys/fcntl.h>

// Module errors
#define LUA_THREAD_ERR_NOT_ENOUGH_MEMORY    	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  0)
#define LUA_THREAD_ERR_NOT_ALLOWED          	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  1)
#define LUA_THREAD_ERR_NON_EXISTENT         	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  2)
#define LUA_THREAD_ERR_CANNOT_START         	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  3)
#define LUA_THREAD_ERR_INVALID_STACK_SIZE   	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  4)
#define LUA_THREAD_ERR_INVALID_PRIORITY     	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  5)
#define LUA_THREAD_ERR_INVALID_CPU_AFFINITY 	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  6)
#define LUA_THREAD_ERR_CANNOT_MONITOR_AS_TABLE 	(DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  7)
#define LUA_THREAD_ERR_INVALID_THREAD_ID	    (DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  8)
#define LUA_THREAD_ERR_GET_TASKLIST	          (DRIVER_EXCEPTION_BASE(THREAD_DRIVER_ID) |  9)

// Register driver and messages
DRIVER_REGISTER_BEGIN(THREAD,thread,0,NULL,NULL);
	DRIVER_REGISTER_ERROR(THREAD, thread, NotEnoughtMemory, "not enough memory", LUA_THREAD_ERR_NOT_ENOUGH_MEMORY);
	DRIVER_REGISTER_ERROR(THREAD, thread, NotAllowed, "not allowed", LUA_THREAD_ERR_NOT_ALLOWED);
	DRIVER_REGISTER_ERROR(THREAD, thread, NonExistentThread, "non-existent thread", LUA_THREAD_ERR_NON_EXISTENT);
	DRIVER_REGISTER_ERROR(THREAD, thread, CannotStart, "cannot start thread", LUA_THREAD_ERR_CANNOT_START);
	DRIVER_REGISTER_ERROR(THREAD, thread, InvalidStackSize, "invalid stack size", LUA_THREAD_ERR_INVALID_STACK_SIZE);
	DRIVER_REGISTER_ERROR(THREAD, thread, InvalidPriority, "invalid priority", LUA_THREAD_ERR_INVALID_PRIORITY);
	DRIVER_REGISTER_ERROR(THREAD, thread, InvalidCPUAffinity, "invalid CPU affinity", LUA_THREAD_ERR_INVALID_CPU_AFFINITY);
	DRIVER_REGISTER_ERROR(THREAD, thread, CannotMonitorAsTable, "you can't monitor thread as table", LUA_THREAD_ERR_CANNOT_MONITOR_AS_TABLE);
	DRIVER_REGISTER_ERROR(THREAD, thread, InvalidThreadId, "invalid thread id", LUA_THREAD_ERR_INVALID_THREAD_ID);
	DRIVER_REGISTER_ERROR(THREAD, thread, GetTaskList, "cannot get tasklist", LUA_THREAD_ERR_GET_TASKLIST);
DRIVER_REGISTER_END(THREAD,thread,0,NULL,NULL);

typedef struct {
	pthread_t pthread;
	lthread_t *lthread;
} lcleanup_info_t;

extern pthread_t lua_thread;

static void cleanup(void *args) {
	lcleanup_info_t *info = (lcleanup_info_t *)args;

	// Get pthread
	struct pthread *pthread = _pthread_get(info->pthread);

	if (pthread) {
	    // Both references were created in the PARENT state's registry, so
	    // both unrefs belong on PL (the old code unref'd function_ref on
	    // the child). The exiting task releases them under the VM lock;
	    // the GC then collects the thread object.
	    lua_lock(info->lthread->PL);
		luaL_unref(info->lthread->PL, LUA_REGISTRYINDEX, info->lthread->function_ref);
		luaL_unref(info->lthread->PL, LUA_REGISTRYINDEX, info->lthread->thread_ref);
		lua_unlock(info->lthread->PL);
	}

	free(info->lthread);
	free(info);
}

void lthread_init(void *arg) {
	lthread_t *thread = (struct lthread *)arg;

	uxSetLThread(thread);
}

void *lthread_start_task(void *arg) {
	lthread_t *thread = (struct lthread *)arg;

	// No argument check here: new_thread already ran it in the parent,
	// protected by the parent's lua_pcall. Checking here would be an
	// unprotected throw across the task boundary. The body runs inside
	// lua_pcall, which holds the VM lock.
	//
	// Create and populate cleanup info
	lcleanup_info_t *info = malloc(sizeof(lcleanup_info_t));
	if (!info) {
		free(thread);
		lua_writestringerror("%s\n", "not enough memory");
		pthread_exit(NULL);
	}

	info->pthread = pthread_self();
	info->lthread = thread;

	// Set cleanup handlers
	pthread_cleanup_push(cleanup, (void *)info);

	// Execute thread function
	int status = lua_pcall(thread->L, 0, 0, 0);
	if (status != LUA_OK) {
#if LUA_USE_BLOCK_CONTEXT
	    BlockContext *bctx;
	    if ((bctx = luaVB_getBlock(thread->L, NULL)) != NULL) {
			lua_pop(thread->L, 1);
	    } else {
#endif // LUA_USE_BLOCK_CONTEXT
			// If error have not been raised inside a block execution context, write it
			// to the console
			const char *msg = lua_tostring(thread->L, -1);
			lua_writestringerror("%s\n", msg);
			lua_pop(thread->L, 1);
#if LUA_USE_BLOCK_CONTEXT
	    }
#endif //LUA_USE_BLOCK_CONTEXT

		pthread_exit(NULL);
	}

	pthread_cleanup_pop(1);

	pthread_exit(NULL);
}

static int lthread_suspend_pthreads(lua_State *L, int thid) {
	task_info_t *info;
	task_info_t *cinfo;
	int suspended = 0;
	int check = 0;

	// Sanity checks
	if ((thid < 1) && (thid != -1)) {
		luaL_exception(L, LUA_THREAD_ERR_INVALID_THREAD_ID);
	}

	if (thid == lua_thread) {
		luaL_exception_extended(L, LUA_THREAD_ERR_NOT_ALLOWED, "lua main thread can not be suspended");
	}

	// Check that thid exists
	if (thid != -1) {
		check = 1;
	}

	info = GetTaskInfo();
	if (!info) {
		luaL_exception(L, LUA_THREAD_ERR_GET_TASKLIST);
	}

	cinfo = info;
	while (cinfo->stack_size > 0) {
		if ((cinfo->task_type == 2) && (cinfo->thid != lua_thread)) {
			if (thid && (cinfo->thid == thid)) {
				_pthread_suspend(cinfo->thid);
				suspended++;
				break;
			} else if (thid == -1) {
				_pthread_suspend(cinfo->thid);
				suspended++;
			}
		}
		cinfo++;
	}

	free(info);

	if (!suspended && check) {
		luaL_exception_extended(L, LUA_THREAD_ERR_NON_EXISTENT, "or is not a Lua thread");
	}

	return 0;
}

static int lthread_resume_pthreads(lua_State *L, int thid) {
	task_info_t *info;
	task_info_t *cinfo;
	int resumed = 0;
	int check = 0;

	if ((thid < 1) && (thid != -1)) {
		luaL_exception(L, LUA_THREAD_ERR_INVALID_THREAD_ID);
	}

	if (thid == lua_thread) {
		luaL_exception_extended(L, LUA_THREAD_ERR_NOT_ALLOWED, "lua main thread can not be suspended");
	}

	// Check that thid exists
	if (thid != -1) {
		check = 1;
	}

	info = GetTaskInfo();
	if (!info) {
		luaL_exception(L, LUA_THREAD_ERR_GET_TASKLIST);
	}

	cinfo = info;
	while (cinfo->stack_size > 0) {
		if ((cinfo->task_type == 2) && (cinfo->thid != lua_thread)) {
			if (thid && (cinfo->thid == thid)) {
				_pthread_resume(cinfo->thid);
				resumed++;
				break;
			} else if (thid == -1) {
				_pthread_resume(cinfo->thid);
				resumed++;
			}
		}
		cinfo++;
	}

	free(info);

	if (!resumed && check) {
		luaL_exception_extended(L, LUA_THREAD_ERR_NON_EXISTENT, "or is not a Lua thread");
	}

	return 0;
}

// Stop one Lua thread cooperatively: freeze it wherever it is, then delete
// it only when it cannot own the VM lock (never vTaskDelete a lock owner —
// that is the owner-dead freeze). When called from Lua the calling task
// owns the VM lock, so the target is always parked with zero holds; the
// suspend-then-check-then-kill sequence keeps the guarantee even if a
// future caller does not hold the lock.
//
// Returns 0 stopped, 1 skipped (owns the VM lock; warned, left running),
// 2 for the calling thread itself.
static int lthread_stop_one(lua_State *L, task_info_t *cinfo) {
	struct pthread *tptr = _pthread_get(cinfo->thid);
	TaskHandle_t ttask = tptr ? tptr->task : NULL;
	TaskHandle_t self = xTaskGetCurrentTaskHandle();

	if (ttask == self) {
		// Never suspend or kill the calling thread from here.
		return 2;
	}

	if (ttask) {
		// Freeze the task wherever it is before any decision: from here it
		// can neither run Lua nor acquire the VM lock.
		vTaskSuspend(ttask);
	}

	if ((ttask != NULL) && LuaLockOwnedByTask(ttask)) {
		// Not reachable from a Lua binding; warn and leave the task alive
		// (its resumption may clear an earlier pthread suspend).
		lua_writestringerror("%s", "thread: refusing to stop a task that owns the VM lock\n");
		vTaskResume(ttask);
		return 1;
	}

	_pthread_stop(cinfo->thid);

	luaL_unref(L, LUA_REGISTRYINDEX, cinfo->lthread->function_ref);
	luaL_unref(L, LUA_REGISTRYINDEX, cinfo->lthread->thread_ref);

	_pthread_free(cinfo->thid, 1);
	free(cinfo->lthread);

	return 0;
}

// Internal, non-throwing walk. Returns 0 on success, -1 when the task list
// is unavailable, -2 for an invalid thid, 2 when the asked-for thread is the
// calling thread, 3 when the asked-for thread does not exist or is not a
// Lua thread.
static int lthread_stop_pthreads_impl(lua_State *L, int thid) {
	task_info_t *info;
	task_info_t *cinfo;
	int found = 0;

	if ((thid < 1) && (thid != -1)) {
		return -2;
	}

	info = GetTaskInfo();
	if (!info) {
		return -1;
	}

	cinfo = info;
	while (cinfo->stack_size > 0) {
		if ((cinfo->task_type == 2) && (cinfo->thid != lua_thread)) {
			int rc;

			if (thid && (cinfo->thid == thid)) {
				rc = lthread_stop_one(L, cinfo);
				if (rc == 0) {
					found = 1;
					break;
				} else if (rc == 1) {
					found = 1;  // skipped: asked-for thread exists
				} else {
					return 2;  // self
				}
			} else if (thid == -1) {
				rc = lthread_stop_one(L, cinfo);
				// rc 1 (VM-lock owner) and 2 (self) are silently skipped
				// here: stop-all must not die on an uncooperative thread.
			}
		}
		cinfo++;
	}

	free(info);

	if (!found && (thid != -1)) {
		return 3;
	}

	return 0;
}

static int lthread_stop_pthreads(lua_State *L, int thid) {
	int rc;

	if (thid == lua_thread) {
		luaL_exception_extended(L, LUA_THREAD_ERR_NOT_ALLOWED, "lua main thread can not be stopped");
	}

	rc = lthread_stop_pthreads_impl(L, thid);

	if (rc == -2) {
		luaL_exception(L, LUA_THREAD_ERR_INVALID_THREAD_ID);
	}

	if (rc == -1) {
		luaL_exception(L, LUA_THREAD_ERR_GET_TASKLIST);
	}

	if (rc == 2) {
		luaL_exception_extended(L, LUA_THREAD_ERR_NOT_ALLOWED, "cannot stop the calling thread from inside it");
	}

	if (rc == 3) {
		luaL_exception_extended(L, LUA_THREAD_ERR_NON_EXISTENT, "or is not a Lua thread");
	}

	return 0;
}

// VM shutdown: stop every Lua thread, then close the VM, all under the VM
// lock. Called from luaos_main on the restart path — runs outside any Lua
// protected call, so it must never throw (the internal, non-throwing walk
// is used). Parked threads are frozen and deleted with the lock free.
void LuaStopAllThreadsAndClose(lua_State *L) {
	LuaLock(L);

	(void)lthread_stop_pthreads_impl(L, -1);

	// The lock's last hold is released without the state: lua_close
	// (next statement) frees it, so the per-state hold counter dies with
	// it; the global mutex outlives the VM.
	lua_close(L);
	LuaUnlockNoState();
}

static int lthread_list(lua_State *L) {
	char status[5];
	char type[7];
	uint8_t table = 0;
	uint8_t monitor = 0;
	uint8_t all = 0;
	task_info_t *info;
	task_info_t *cinfo;

	// Check if user wants result as a table, or wants result
	// on the console
	if (lua_gettop(L) > 0) {
		luaL_checktype(L, 1, LUA_TBOOLEAN);
		if (lua_toboolean(L, 1)) {
			table = 1;
		}
	}

	// Check if user wants to monitor threads at regular intervals
	if (lua_gettop(L) > 1) {
		luaL_checktype(L, 2, LUA_TBOOLEAN);
		if (lua_toboolean(L, 2)) {
			monitor = 1;
		}
	}

	// Check if user wants to list all threads
	if (lua_gettop(L) > 2) {
		luaL_checktype(L, 3, LUA_TBOOLEAN);
		if (lua_toboolean(L, 3)) {
			all = 1;
		}
	}

	if (table && monitor) {
		return luaL_exception(L, LUA_THREAD_ERR_CANNOT_MONITOR_AS_TABLE);
	}

	if (monitor) {
		console_clear();
		console_hide_cursor();
	}

	monitor_loop:
	info = GetTaskInfo();
	if (!info) {
		luaL_exception(L, LUA_THREAD_ERR_GET_TASKLIST);
	}

	if (monitor) {
		console_gotoxy(0,0);
		printf("Monitoring threads every 0.5 seconds\n\n");
	}

	if (!table) {
#ifdef CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
		printf("-----------------------------------------------------------------------------------------------------\n");
		printf("           |        |                  |        |        CPU        |            STACK               \n");
		printf("THID       | TYPE   | NAME             | STATUS | CORE   PRIO     %% |   SIZE     FREE     USED      \n");
		printf("-----------------------------------------------------------------------------------------------------\n");
#else
		printf("-----------------------------------------------------------------------------------------------\n");
		printf("           |        |                  |        |      |      |            STACK               \n");
		printf("THID       | TYPE   | NAME             | STATUS | CORE | PRIO |   SIZE     FREE     USED       \n");
		printf("-----------------------------------------------------------------------------------------------\n");
#endif
	} else {
		lua_newtable(L);
	}

	// For each Lua thread ...
	int table_row = 0;

	cinfo = info;
	while (cinfo->stack_size > 0) {
		if ((cinfo->task_type != 2) && (!all)) {
			cinfo++;
			continue;
		}

		// Get status
		switch (cinfo->status) {
			case StatusRunning: strcpy(status,"run"); break;
			case StatusSuspended: strcpy(status,"susp"); break;
			default:
			strcpy(status,"");
		}

		switch (cinfo->task_type) {
			case 0: strcpy(type,"task"); break;
			case 1: strcpy(type,"thread"); break;
			case 2: strcpy(type,"lua"); break;
		}

		if (!table) {
			printf(
#ifdef CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
					"%10d   %-6s   %-16s   %-6s   % 4d   % 4d   % 3d   % 6d   % 6d   % 6d (% 3d%%)   \n",
#else
					"%10d   %-6s   %-16s   %-6s   % 4d   % 4d   % 6d   % 6d   % 6d (% 3d%%)   \n",
#endif
					cinfo->thid,
					type,
					cinfo->name,
					status,
					cinfo->core,
					cinfo->prio,
#ifdef CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
					cinfo->cpu_usage,
#endif
					cinfo->stack_size,
					cinfo->free_stack,
					cinfo->stack_size - cinfo->free_stack,
					(int)(100 * ((float)(cinfo->stack_size - cinfo->free_stack) / (float)cinfo->stack_size))
			);
		} else {

			lua_pushnumber(L, ++table_row); //row index
			lua_newtable(L);

			lua_pushinteger(L, cinfo->thid);
			lua_setfield (L, -2, "thid");

			lua_pushstring(L, type);
			lua_setfield (L, -2, "type");

			lua_pushstring(L, cinfo->name);
			lua_setfield (L, -2, "name");

			lua_pushstring(L, status);
			lua_setfield (L, -2, "status");

			lua_pushinteger(L, cinfo->core);
			lua_setfield (L, -2, "core");

			lua_pushinteger(L, cinfo->prio);
			lua_setfield (L, -2, "prio");

#ifdef CONFIG_FREERTOS_GENERATE_RUN_TIME_STATS
			lua_pushinteger(L, cinfo->cpu_usage);
			lua_setfield (L, -2, "usage");
#endif

			lua_pushinteger(L, cinfo->stack_size);
			lua_setfield (L, -2, "stack_size");

			lua_pushinteger(L, cinfo->free_stack);
			lua_setfield (L, -2, "free_stack");

			lua_pushinteger(L, cinfo->stack_size - cinfo->free_stack);
			lua_setfield (L, -2, "used_stack");

			lua_settable( L, -3 );
		}

		cinfo++;
	}

	free(info);

	if (monitor) {
		printf("\n\nPress q for exit");

		char press;

		int flags = fcntl(fileno(stdin), F_GETFL, 0);
		(void)fcntl(fileno(stdin), F_SETFL, flags | O_NONBLOCK);

		if (read(fileno(stdin), &press, 1) == 1) {
			if ((press == 'q') || (press == 'Q')) {
				(void)fcntl(fileno(stdin), F_SETFL, flags);
				console_show_cursor();
				printf("\r\n");

				return table;
			}
		}

		(void)fcntl(fileno(stdin), F_SETFL, flags);

		usleep(500 * 1000);
		goto monitor_loop;
	}

	return table;
}

static int new_thread(lua_State* L, int run) {
	struct lthread *thread;
	pthread_attr_t attr;
	struct sched_param sched;
	int res;
	pthread_t id;
	int retries;

	// Get stack size, priotity and cpu affinity
	int stack = luaL_optinteger(L, 2, CONFIG_LUA_RTOS_LUA_THREAD_STACK_SIZE);
	int priority = luaL_optinteger(L, 3, CONFIG_LUA_RTOS_LUA_THREAD_PRIORITY);
	int affinity = luaL_optinteger(L, 4, CONFIG_LUA_RTOS_LUA_THREAD_CPU);
	const char *name = luaL_optstring(L, 5, "lua_thread");

	// Sanity checks
	if (stack < PTHREAD_STACK_MIN) {
		return luaL_exception(L, LUA_THREAD_ERR_INVALID_STACK_SIZE);
	}

	if ((priority < ESP_TASK_PRIO_MIN + 3) || (priority > ESP_TASK_PRIO_MAX)) {
		return luaL_exception(L, LUA_THREAD_ERR_INVALID_PRIORITY);
	}

	if ((affinity < 0) || (affinity > 1)) {
		return luaL_exception(L, LUA_THREAD_ERR_INVALID_CPU_AFFINITY);
	}

	// Allocate space for lthread info
	thread = (struct lthread *)malloc(sizeof(struct lthread));
	if (!thread) {
		return luaL_exception(L, LUA_THREAD_ERR_NOT_ENOUGH_MEMORY);
	}

	// Check for argument is a function, and store it's reference
	luaL_checktype(L, 1, LUA_TFUNCTION);
	thread->function_ref = luaL_ref(L, LUA_REGISTRYINDEX);

	// Create a new state, move function to it and store thread reference
	thread->PL = L;
	thread->L = lua_newthread(L);

	// (Lua-RTOS) The thread runs on its own pthread with 'stack'
	// bytes of C stack (default CONFIG_LUA_RTOS_LUA_THREAD_STACK_SIZE).
	// Tether the Lua C-call depth counter to that real stack, at the
	// measured resume-chain cost per level: with the compiled-in
	// LUAI_MAXCCALLS=200 a 10 KB thread reached real C-stack exhaustion
	// long before the counter tripped ("works in REPL, panics in
	// thread" — the coroutine.lua sieve crashed this way).
	lua_setcstackbytes(thread->L, (size_t)stack,
	                   LUA_CSTACK_BYTES_PER_RESUME_LEVEL);

	thread->thread_ref = luaL_ref(L, LUA_REGISTRYINDEX);

	lua_rawgeti(L, LUA_REGISTRYINDEX, thread->function_ref);

	// Ensure that we have only the thread function in the lua stack prior to
	// move it to the lua thread stack
	lua_settop(L, 1);

    lua_xmove(L, thread->L, 1);

	// Init thread attributes
	pthread_attr_init(&attr);

	// Set stack size
	pthread_attr_setstacksize(&attr, stack);

	// Set priority
	sched.sched_priority = priority;
	pthread_attr_setschedparam(&attr, &sched);

	// Set CPU
	cpu_set_t cpu_set = CPU_INITIALIZER;

	CPU_SET(affinity, &cpu_set);

	pthread_attr_setaffinity_np(&attr, sizeof(cpu_set_t), &cpu_set);
	pthread_attr_setinitialstate_np(&attr, PTHREAD_INITIAL_STATE_SUSPEND);
	pthread_attr_setinitfunc_np(&attr, lthread_init);
	pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);

	retries = 0;

	retry:
	res = pthread_create(&id, &attr, lthread_start_task, thread);
	if (res) {
		if ((res == ENOMEM) && (retries < 4)) {
			luaC_checkGC(L); /* stack grow uses memory */
			luaD_checkstack(L, LUA_MINSTACK); /* ensure minimum stack size */

			retries++;
			goto retry;
		}

		luaL_unref(L, LUA_REGISTRYINDEX, thread->function_ref);
		luaL_unref(L, LUA_REGISTRYINDEX, thread->thread_ref);
		free(thread);
		return luaL_exception_extended(L, LUA_THREAD_ERR_CANNOT_START, strerror(res));
	}

	pthread_setname_np(id, name);

	lua_pushinteger(L, id);

	if (run) {
		_pthread_resume(id);
	}

	return 1;
}

// Create a new thread and run it
static int lthread_start(lua_State* L) {
	return new_thread(L, 1);
}

// Create a new thread in suspended mode
static int lthread_create(lua_State* L) {
	return new_thread(L, 0);
}

static int lthread_self(lua_State* L) {
    lua_pushinteger(L, pthread_self());

    return 1;
}

static int lthread_create_mutex(lua_State* L) {
	// Init mutex
	pthread_mutexattr_t attr;

	int type = luaL_optinteger(L, 1, PTHREAD_MUTEX_RECURSIVE);

	mutex_userdata *mtx = (mutex_userdata *)lua_newuserdata(L, sizeof(mutex_userdata));

	pthread_mutexattr_init(&attr);
	pthread_mutexattr_settype(&attr, type);

	mtx->mtx = PTHREAD_MUTEX_INITIALIZER;
	pthread_mutex_init(&mtx->mtx, &attr);

	luaL_getmetatable(L, "thread.mutex");
	lua_setmetatable(L, -2);

	return 1;
}

static int lthread_lock(lua_State* L) {
	mutex_userdata *mtx = NULL;

	mtx = (mutex_userdata *)luaL_checkudata(L, 1, "thread.mutex");
	luaL_argcheck(L, mtx, 1, "mutex expected");

	pthread_mutex_lock(&mtx->mtx);

	return 0;
}

static int lthread_unlock(lua_State* L) {
	mutex_userdata *mtx = NULL;

	mtx = (mutex_userdata *)luaL_checkudata(L, 1, "thread.mutex");
	luaL_argcheck(L, mtx, 1, "mutex expected");

	pthread_mutex_unlock(&mtx->mtx);

	return 0;
}

static int lthread_trylock(lua_State* L) {
	mutex_userdata *mtx = NULL;

	mtx = (mutex_userdata *)luaL_checkudata(L, 1, "thread.mutex");
	luaL_argcheck(L, mtx, 1, "mutex expected");

	int res = pthread_mutex_trylock(&mtx->mtx);
	if (res == EBUSY) {
		lua_pushboolean(L, 0);
	} else {
		lua_pushboolean(L, 1);
	}

	return 1;
}

static int lthread_sleep(lua_State* L) {
	int seconds;

	// Check argument (seconds)
	seconds = luaL_checkinteger(L, 1);

	// Release the VM lock for the whole sleep so other Lua tasks
	// interleave; re-acquire every hold before returning to the VM
	// (see sys/lua_adds.inc).
	int vm_holds = LuaSuspendVM(L);
	sleep(seconds);
	LuaResumeVM(L, vm_holds);

	return 0;
}

static int lthread_sleepms(lua_State* L) {
	int milliseconds;

	// Check argument (seconds)
	milliseconds = luaL_checkinteger(L, 1);

	// See lthread_sleep.
	int vm_holds = LuaSuspendVM(L);
	usleep(milliseconds * 1000);
	LuaResumeVM(L, vm_holds);

	return 0;
}

static int lthread_sleepus(lua_State* L) {
	int useconds;

	// Check argument (seconds)
	useconds = luaL_checkinteger(L, 1);

	// See lthread_sleep.
	int vm_holds = LuaSuspendVM(L);
	usleep(useconds);
	LuaResumeVM(L, vm_holds);

	return 0;
}

// Suspend all threads, or a specific thread
static int lthread_suspend(lua_State* L) {
	return lthread_suspend_pthreads(L, luaL_optinteger(L, 1, -1));
}

// Resume all threads, or a specific thread
static int lthread_resume(lua_State* L) {
	return lthread_resume_pthreads(L, luaL_optinteger(L, 1, -1));
}

// Stop all threads, or a specific thread
static int lthread_stop(lua_State* L) {
	return lthread_stop_pthreads(L, luaL_optinteger(L, 1, -1));
}

static int lthread_status(lua_State* L) {
	// Get pthread
	struct pthread *pthread = _pthread_get(luaL_checkinteger(L, 1));

	if (pthread) {
		// Get Lua RTOS specific TCB parts for current task
		lua_rtos_tcb_t *lua_rtos_tcb;

		if ((lua_rtos_tcb = pvTaskGetThreadLocalStoragePointer(pthread->task, THREAD_LOCAL_STORAGE_POINTER_ID))) {
			switch (lua_rtos_tcb->status) {
				case StatusRunning: lua_pushstring(L,"running"); break;
				case StatusSuspended: lua_pushstring(L,"suspended"); break;
			}

			return 1;
		}
	}

	return 0;
}

#include "modules.h"

static const LUA_REG_TYPE thread[] = {
    { LSTRKEY( "status"      ),			LFUNCVAL( lthread_status        ) },
    { LSTRKEY( "create"      ),			LFUNCVAL( lthread_create        ) },
    { LSTRKEY( "self"        ),          LFUNCVAL( lthread_self          ) },
    { LSTRKEY( "createmutex" ),			LFUNCVAL( lthread_create_mutex  ) },
    { LSTRKEY( "start"       ),			LFUNCVAL( lthread_start         ) },
    { LSTRKEY( "suspend"     ),			LFUNCVAL( lthread_suspend       ) },
    { LSTRKEY( "resume"      ),			LFUNCVAL( lthread_resume        ) },
    { LSTRKEY( "stop"        ),			LFUNCVAL( lthread_stop          ) },
    { LSTRKEY( "list"        ),			LFUNCVAL( lthread_list          ) },
    { LSTRKEY( "sleep"       ),			LFUNCVAL( lthread_sleep         ) },
    { LSTRKEY( "sleepms"     ),			LFUNCVAL( lthread_sleepms       ) },
    { LSTRKEY( "sleepus"     ),			LFUNCVAL( lthread_sleepus       ) },
    { LSTRKEY( "usleep"      ),			LFUNCVAL( lthread_sleepus       ) },

    { LSTRKEY( "Lock"    		    ),	LINTVAL( PTHREAD_MUTEX_NORMAL    ) },
    { LSTRKEY( "RecursiveLock"      ),	LINTVAL( PTHREAD_MUTEX_RECURSIVE ) },

	DRIVER_REGISTER_LUA_ERRORS(thread)
	{ LNILKEY, LNILVAL }
};

static int lthread_destroy_mutex(lua_State* L) {
	mutex_userdata *mtx = NULL;

	mtx = (mutex_userdata *)luaL_checkudata(L, 1, "thread.mutex");
	luaL_argcheck(L, mtx, 1, "mutex expected");

	int res = pthread_mutex_destroy(&mtx->mtx);
	if (res == EBUSY) {
		return luaL_exception(L, EINVAL);  // locked mutexes cannot be destroyed
	}

	return 0;
}

// (Lua-RTOS) See the pthread-destroy-convention note in
// notes/design-flaws.md: every thread.createmutex() object gets a __gc, so
// a mutex a script abandons is destroyed instead of leaked. A still-locked
// mutex is refused by pthread_mutex_destroy (EBUSY): it is logged and
// left alive rather than destroyed under a holder's feet.
static int lthread_mutex_gc(lua_State *L) {
	mutex_userdata *mtx = (mutex_userdata *)luaL_checkudata(L, 1, "thread.mutex");

	int res = pthread_mutex_destroy(&mtx->mtx);
	if (res == EBUSY) {
		syslog(LOG_WARNING, "thread: abandoning a locked mutex, it is left alive");
	} else if (res != 0) {
		syslog(LOG_ERR, "thread: destroying a mutex failed (%d)", res);
	}

	return 0;
}

static const LUA_REG_TYPE mutex_map[] = {
	{ LSTRKEY( "lock"        ),   LFUNCVAL( lthread_lock    ) },
	{ LSTRKEY( "unlock"      ),   LFUNCVAL( lthread_unlock  ) },
	{ LSTRKEY( "trylock"     ),   LFUNCVAL( lthread_trylock ) },
	{ LSTRKEY( "destroy"     ),   LFUNCVAL( lthread_destroy_mutex ) },
    { LSTRKEY( "__metatable" ),	  LROVAL  ( mutex_map       ) },
	{ LSTRKEY( "__index"     ),   LROVAL  ( mutex_map       ) },
	{ LSTRKEY( "__gc"        ),   LFUNCVAL( lthread_mutex_gc ) },
	{ LNILKEY, LNILVAL }
};

int luaopen_thread(lua_State* L) {
	luaL_newmetarotable(L,"thread.mutex", (void *)mutex_map);
	
	return 0;
} 
 
MODULE_REGISTER_ROM(THREAD, thread, thread, luaopen_thread, 1);

#endif
