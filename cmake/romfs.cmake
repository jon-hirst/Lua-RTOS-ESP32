#
# Build the ROMFS image and link it into the firmware.
#
# Adapted from the Lua RTOS Make-based build system
# (components/romfs_image/component.mk + components/mkromfs/) for the
# ESP-IDF v5.x CMake build.
#
# The file system content is assembled by cmake/fs-prepare.cmake into
# build/tmp-fs (fs_images/<board> plus component fs.cmake fragments), packed
# by the mkromfs host tool into build/romfs.img, converted by objcopy into an
# Xtensa ELF object that defines _romfs_start/_romfs_end (section
# .rodata.romfs, placed together with the other flash rodata by the generated
# linker scripts) and linked directly into the firmware binary.
#
# sys/vfs/romfs.c mounts the file system from _romfs_start, so updating the
# Lua scripts and flashing the firmware is all that is needed; no separate
# file system flash step is required.
#

if("${CONFIG_LUA_RTOS_USE_ROM_FS}" STREQUAL "y")
  idf_build_get_property(project_path PROJECT_DIR)
  idf_build_get_property(idf_target IDF_TARGET)

  set(project_build_dir "${CMAKE_BINARY_DIR}")
  set(mkromfs_exe "${project_path}/mkromfs/src/mkromfs")
  set(romfs_img "${project_build_dir}/romfs.img")
  set(romfs_img_o "${project_build_dir}/romfs.img.o")
  set(romfs_content_stamp "${project_build_dir}/.romfs_content.stamp")

  # Build the mkromfs host tool on demand (sources under mkromfs/src)
  add_custom_command(
    OUTPUT "${mkromfs_exe}"
    COMMAND make -C "${project_path}/mkromfs/src"
    WORKING_DIRECTORY "${project_path}/mkromfs/src"
    VERBATIM
  )

  # Always run at every build: re-assemble the file system content into
  # build/tmp-fs and touch a stamp, so the image rule below is forced to
  # re-run and the firmware always contains a fresh ROMFS built from the
  # current fs_images content and component fragments.
  add_custom_target(romfs_content ALL
    COMMAND ${CMAKE_COMMAND}
      -DFS_ROOT_PATH=${FS_ROOT_PATH}
      -DBOARD_FILE_SYSTEM=${BOARD_FILE_SYSTEM}
      -P "${project_path}/cmake/fs-prepare.cmake"
    COMMAND ${CMAKE_COMMAND} -E touch "${romfs_content_stamp}"
    BYPRODUCTS "${romfs_content_stamp}"
    WORKING_DIRECTORY "${project_path}"
    VERBATIM
  )

  # Pack the content into build/romfs.img and convert it into an Xtensa
  # object with _romfs_start/_romfs_end symbols. Rename the section to
  # .rodata.romfs so the generated flash sections script places it in the
  # flash rodata region (matches *(.rodata.*)), instead of being handled as
  # an orphan section.
  find_program(romfs_objcopy
    NAMES "xtensa-${idf_target}-elf-objcopy" "xtensa-esp-elf-objcopy"
  )
  if(NOT romfs_objcopy)
    message(FATAL_ERROR "No xtensa objcopy found: cannot embed the ROMFS image.")
  endif()

  add_custom_command(
    OUTPUT "${romfs_img}" "${romfs_img_o}"
    COMMAND "${mkromfs_exe}" -c tmp-fs -i "${romfs_img}"
    COMMAND ${romfs_objcopy}
      -I binary -O elf32-xtensa-le -B xtensa
      --rename-section .data=.rodata.romfs
      --redefine-sym _binary_romfs_img_start=_romfs_start
      --redefine-sym _binary_romfs_img_end=_romfs_end
      --strip-symbol _binary_romfs_img_size
      romfs.img romfs.img.o
    DEPENDS "${romfs_content_stamp}" "${mkromfs_exe}"
    WORKING_DIRECTORY "${project_build_dir}"
    VERBATIM
  )

  # Add the image object to the firmware executable as a plain source object,
  # which CMake always links in (no archive pull-order issues with libsys.a,
  # which references _romfs_start from sys/vfs/romfs.c). Adding it via
  # target_sources also tells the generator how to build romfs.img.o.
  set(elf_target "${CMAKE_PROJECT_NAME}.elf")
  if(TARGET "${elf_target}")
    target_sources("${elf_target}" PRIVATE ${romfs_img_o})
    add_dependencies("${elf_target}" romfs_content)
  else()
    message(WARNING "ROMFS enabled, but not found ${elf_target}: the ROMFS image cannot be linked in.")
  endif()
endif()
