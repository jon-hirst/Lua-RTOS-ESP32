# Lua Execution Stack Memory Allocation on ESP32-S3

## Linker Memory Map

The linker memory map for the main application is at:

```
build/Lua-RTOS.map
```

The bootloader has its own map at `build/bootloader/bootloader.map`.

---

## Where the Lua Execution Stack is Allocated

On an ESP32-S3 with external SPIRAM, the Lua execution stack is allocated in **external SPIRAM**, in the virtual address range starting at `0x3C000000`.

### Evidence

**1. The allocator function — `lauxlib.c:1187`**

`lua_newstate` is called with `luaL_alloc` as its allocator:

```c
lua_State *L = lua_newstate(luaL_alloc, NULL, luaL_makeseed(NULL));
```

**2. `luaL_alloc` explicitly requests SPIRAM — `lauxlib.c:1051-1058`**

```c
void *luaL_alloc (void *ud, void *ptr, size_t osize, size_t nsize) {
  UNUSED(ud); UNUSED(osize);
  if (nsize == 0) {
    heap_caps_free(ptr);
    return NULL;
  }
  else
    return heap_caps_realloc(ptr, nsize, MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM);
}
```

Every Lua heap allocation — including the stack array — goes through this function, which always requests SPIRAM via `MALLOC_CAP_SPIRAM`.

**3. The stack array is allocated through that allocator — `lstate.c:163`**

```c
L1->stack.p = luaM_newvector(L, BASIC_STACK_SIZE + EXTRA_STACK, StackValue);
```

Where:
- `LUA_MINSTACK` = 20 (defined in `lua.h`)
- `BASIC_STACK_SIZE` = 2 × `LUA_MINSTACK` = 40 slots
- `EXTRA_STACK` = 5 slots
- Initial allocation: 45 `StackValue` slots

**4. SPIRAM address range confirmed by the linker map**

The `.ext_ram_noinit` section in `build/Lua-RTOS.map` begins at `0x3C173700`, confirming that SPIRAM is mapped from `0x3C000000`.

### Note on `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL`

`sdkconfig.h` sets `CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL 16384`, which routes ordinary `malloc()` calls for allocations under 16 KB to internal RAM. This threshold does **not** apply here: `luaL_alloc` bypasses it by calling `heap_caps_realloc` with `MALLOC_CAP_SPIRAM` directly, so the Lua stack always lands in SPIRAM regardless of its size.

---

## How the Lua Stack Grows

When the stack needs more space, Lua calls `luaD_growstack` (`ldo.c:454`), which calls `luaD_reallocstack` (`ldo.c:423`).

### Stack growth call chain

```
luaD_growstack          (ldo.c:454)
  └─ luaD_reallocstack  (ldo.c:423)
       └─ luaM_reallocvector  (macro, lmem.h:73)
            └─ luaM_realloc_  (lmem.c:176)
                 └─ luaL_alloc  (lauxlib.c:1051)
                      └─ heap_caps_realloc(..., MALLOC_CAP_8BIT|MALLOC_CAP_SPIRAM)
```

`luaM_reallocvector` is a macro defined in `lmem.h`:

```c
#define luaM_reallocvector(L, v, oldn, n, t) \
    (cast(t *, luaM_realloc_(L, v, cast_sizet(oldn) * sizeof(t), \
                                   cast_sizet(n) * sizeof(t))))
```

### Copying the old stack contents

There is **no separate explicit copy** in the Lua source. `heap_caps_realloc` handles copying internally as part of standard `realloc` semantics: if the block cannot be extended in place, it allocates a new block, copies the existing contents, and frees the old block.

### Fixing up internal pointers after reallocation

After the stack moves in memory, every pointer that referred into the old stack must be updated. Lua handles this in two steps inside `luaD_reallocstack`:

1. **Before** the realloc — `relstack` (`ldo.c:353`) converts every pointer-into-the-stack to an integer offset from the stack base:

```c
relstack(L);  /* change pointers to offsets */
newstack = luaM_reallocvector(...);
```

2. **After** the realloc — `correctstack` (`ldo.c:370`) converts the offsets back to pointers relative to the new base address:

```c
correctstack(L, oldstack);  /* change offsets back to pointers */
```

This keeps `L->top`, `L->tbclist`, all open upvalues, and all `CallInfo` frame pointers (`ci->top`, `ci->func`) consistent after the stack has been moved to a new SPIRAM address.

---

## How Much SPIRAM is Available for the Lua Execution Stack

There are two constraints at play: the Lua-imposed ceiling and the size of the SPIRAM heap pool.

### 1. The Lua-imposed ceiling

`LUA_32BITS` is not defined in this project, so on the 32-bit ESP32-S3 the numeric types default to their full-width forms: `lua_Integer` = `long long` (8 bytes) and `lua_Number` = `double` (8 bytes). The largest member of the `Value` union is therefore 8 bytes, which sets the alignment of `TValue` and `StackValue` to 8 bytes:

| Type | Size |
|---|---|
| `Value` union | 8 bytes |
| `TValue` (`Value` + `lu_byte tt_` + padding) | 16 bytes |
| `StackValue` (union of `TValue` and `tbclist` struct) | 16 bytes |

With `sizeof(StackValue)` = 16 bytes, the stack size at each stage is:

| | Slots | Bytes |
|---|---|---|
| Initial allocation | 45 (`BASIC_STACK_SIZE` + `EXTRA_STACK`) | 720 B |
| `LUAI_MAXSTACK` ceiling (`ldo.c:292`) | 8 192 | **128 KB** |
| `ERRORSTACKSIZE` (error-handling headroom) | 8 392 | ~131 KB |

`LUAI_MAXSTACK = 8192` is the hard ceiling. The stack can never grow beyond **128 KB** regardless of how much SPIRAM is free.

### 2. The SPIRAM heap pool

The SPIRAM heap — from which `heap_caps_realloc(..., MALLOC_CAP_SPIRAM)` draws — starts at `0x3C17370C`, which is `_ext_ram_noinit_end` in the linker map: the address immediately after all statically linked SPIRAM sections (`.ext_ram.bss`). Everything above that address is free for runtime allocations.

The total physical SPIRAM size is auto-detected at boot (`CONFIG_SPIRAM_TYPE_AUTO`), so the upper boundary is not fixed in the build. Typical ESP32-S3 modules carry 2 MB, 4 MB, or 8 MB of octal PSRAM, giving at least several hundred KB of SPIRAM heap. This heap is shared with all other Lua heap objects (strings, tables, closures, GC metadata, etc.).

### Summary

The binding constraint is **Lua's own `LUAI_MAXSTACK` limit: 128 KB**. The SPIRAM heap is far larger than that, so the allocator will never refuse a stack growth request on grounds of insufficient space — the Lua stack-overflow error will always trigger first.
