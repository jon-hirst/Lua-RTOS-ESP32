---@meta
---Lua RTOS - virtual machine module definition.
---Source: lua/modules/sys/vm.c

---Enables or disables block-based (visual block) execution context in the
---Lua VM.
---@param enable boolean true to enable block contexts, false to disable
function vm.blocks(enable) end

---@class vm
vm = {}
