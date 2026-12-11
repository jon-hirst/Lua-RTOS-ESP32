set(srcs
	"common/blocks.c"
	"common/cache.c"
	"common/hex.c"
	"common/linenoise.c"
	"common/lrotable.c"
	"common/shell.c"
	"common/sys.c"
#	"modules/bluetooth/bluetooth.c"
	"modules/hw/adc.c"
	"modules/hw/axp2101.c"
	"modules/hw/bma423.c"
	"modules/hw/can.c"
	"modules/hw/ft6x36.c"
	"modules/hw/drv2605.c"
	"modules/hw/cpu.c"
	"modules/hw/encoder.c"
	"modules/hw/gdisplay.c"
	"modules/hw/i2c.c"
	"modules/hw/i2s.c"
	"modules/hw/neopixel.c"
	"modules/hw/pcf8563.c"
	"modules/hw/pio.c"
 	"modules/hw/pwm.c"
	"modules/hw/rcswitch.c"
	"modules/hw/rtc.c"
	"modules/hw/sdisplay.c"
	"modules/hw/sensor.c"
	"modules/hw/servo.c"
	"modules/hw/spi.c"
	"modules/hw/stepper.c"
	"modules/hw/nmea.c"
	"modules/hw/touch.c"
	"modules/hw/uart.c"
#	"modules/hw/ulp.c"
	"modules/lua-cjson/fpconv.c"
	"modules/lua-cjson/lua_cjson.c"
	"modules/lua-cjson/strbuf.c"
	"modules/luasocket/auxiliar.c"
	"modules/luasocket/buffer.c"
	"modules/luasocket/compat.c"
	"modules/luasocket/except.c"
	"modules/luasocket/inet.c"
	"modules/luasocket/io.c"
	"modules/luasocket/luasocket.c"
	"modules/luasocket/mime.c"
	"modules/luasocket/options.c"
	"modules/luasocket/select.c"
	"modules/luasocket/serial.c"
	"modules/luasocket/tcp.c"
	"modules/luasocket/timeout.c"
	"modules/luasocket/udp.c"
	"modules/luasocket/unix.c"
	"modules/luasocket/unixdgram.c"
	"modules/luasocket/unixstream.c"
	"modules/luasocket/usocket.c"
#	"modules/luasocket/usocket.c"
	"modules/middleware/coap.c"
	"modules/middleware/lora.c"
	"modules/middleware/mqtt.c"
	"modules/middleware/websocket.c"
	"modules/misc/lsound.c"
	"modules/net/net.c"
	"modules/sys/crc.c"
	"modules/sys/error.c"
	"modules/sys/event.c"
	"modules/sys/fs.c"
	"modules/sys/lpack.c"
	"modules/sys/md5.c"
	"modules/sys/liolib_adds.c"
	"modules/sys/loslib_adds.c"
	"modules/sys/lua_rtos_main.c"
	"modules/sys/nvs.c"
	"modules/sys/sd.c"
	"modules/sys/thread.c"
	"modules/sys/tmr.c"
	"modules/sys/vm.c"
	"src/lapi.c"
	"src/ltable.c"
	"src/lutf8lib.c"
	"src/lundump.c"
	"src/lvm.c"
	"src/lua.c"
	"src/liolib.c"
	"src/lcode.c"
	"src/lgc.c"
	"src/lopcodes.c"
	"src/linit.c"
	"src/lauxlib.c"
	"src/ldump.c"
	"src/ldo.c"
	"src/ldebug.c"
	"src/lcorolib.c"
	"src/lstate.c"
	"src/ltablib.c"
	"src/lparser.c"
	"src/lstring.c"
	"src/lbaselib.c"
	"src/lobject.c"
	"src/lstrlib.c"
	"src/lmathlib.c"
	"src/ldblib.c"
	"src/lctype.c"
	"src/luac.c"
	"src/lmem.c"
	"src/loslib.c"
	"src/ltm.c"
	"src/loadlib.c"
	"src/lfunc.c"
	"src/llex.c"
	"src/lzio.c"
)

set(fabgl "")

if(CONFIG_IDF_TARGET_ESP32)

  set(fabgl "FabGL")

  list(APPEND srcs
	"modules/hw/FabGL_impl.cpp"
	"modules/hw/FabGL.c"
  )

endif()

set(include_dirs
	"common"
	"src"
	"modules/sys"
)

# FabGL does not propagate its include dirs via PRIV_REQUIRES in IDF v5.5;
# add them explicitly so FabGL_impl.cpp can find fabgl.h.
if(CONFIG_IDF_TARGET_ESP32)
  list(APPEND include_dirs
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src/fonts"
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src/images"
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src/comdrivers"
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src/devdrivers"
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src/dispdrivers"
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src/emudevs"
    "${CMAKE_CURRENT_SOURCE_DIR}/../FabGL/src/network"
  )
endif()

set(fragments
    "iram.lf"
)	   

idf_component_register(
	SRCS "${srcs}"
	INCLUDE_DIRS "${include_dirs}"
	LDFRAGMENTS "${fragments}"
	PRIV_REQUIRES bt wpa_supplicant ulp app_update pthread libcrypt vfs nvs_flash lora sound sys mqtt coap websocket esp_rom rc-switch esp_hw_support hal "${fabgl}"
)

# Force linker to link lua modules enabled in build
set(extra_link_flags "-u luaopen_adc")
list(APPEND extra_link_flags "-u luaopen_axp2101")
list(APPEND extra_link_flags "-u luaopen_bma423")
list(APPEND extra_link_flags "-u luaopen_ft6x36")
list(APPEND extra_link_flags "-u luaopen_drv2605")
list(APPEND extra_link_flags "-u luaopen_can")
list(APPEND extra_link_flags "-u luaopen_cpu")
list(APPEND extra_link_flags "-u luaopen_encoder")
list(APPEND extra_link_flags "-u luaopen_gdisplay")
list(APPEND extra_link_flags "-u luaopen_i2c")
list(APPEND extra_link_flags "-u luaopen_i2s")
list(APPEND extra_link_flags "-u luaopen_nmea")
list(APPEND extra_link_flags "-u luaopen_neopixel")
list(APPEND extra_link_flags "-u luaopen_pcf8563")
list(APPEND extra_link_flags "-u luaopen_pio")
list(APPEND extra_link_flags "-u luaopen_pwm")
list(APPEND extra_link_flags "-u luaopen_rcswitch")
list(APPEND extra_link_flags "-u luaopen_rtc")
list(APPEND extra_link_flags "-u luaopen_sdisplay")
list(APPEND extra_link_flags "-u luaopen_sensor")
list(APPEND extra_link_flags "-u luaopen_servo")
list(APPEND extra_link_flags "-u luaopen_spi")
list(APPEND extra_link_flags "-u luaopen_stepper")
list(APPEND extra_link_flags "-u luaopen_touch")
list(APPEND extra_link_flags "-u luaopen_uart")
list(APPEND extra_link_flags "-u luaopen_vga")
#list(APPEND extra_link_flags "-u luaopen_ulp")
#list(APPEND extra_link_flags "-u luaopen_bt")
list(APPEND extra_link_flags "-u luaopen_coap")
list(APPEND extra_link_flags "-u luaopen_ws")
list(APPEND extra_link_flags "-u luaopen_lora")
list(APPEND extra_link_flags "-u luaopen_mqtt")
list(APPEND extra_link_flags "-u luaopen_sound")
list(APPEND extra_link_flags "-u luaopen_net")
list(APPEND extra_link_flags "-u luaopen_crc")
list(APPEND extra_link_flags "-u luaopen_event")
list(APPEND extra_link_flags "-u luaopen_fs")
list(APPEND extra_link_flags "-u luaopen_pack")
list(APPEND extra_link_flags "-u luaopen_md5")
list(APPEND extra_link_flags "-u luaopen_nvs")
list(APPEND extra_link_flags "-u luaopen_sd")
list(APPEND extra_link_flags "-u luaopen_thread")
list(APPEND extra_link_flags "-u luaopen_tmr")
list(APPEND extra_link_flags "-u luaopen_vm")

list(APPEND extra_link_flags "-u luaopen_coroutine")
list(APPEND extra_link_flags "-u luaopen_debug")
list(APPEND extra_link_flags "-u luaopen_math")
list(APPEND extra_link_flags "-u luaopen_os")
list(APPEND extra_link_flags "-u luaopen_string")
list(APPEND extra_link_flags "-u luaopen_table")
list(APPEND extra_link_flags "-u luaopen_utf8")

target_link_libraries(${COMPONENT_LIB} INTERFACE "${extra_link_flags}")

target_compile_options(${COMPONENT_LIB} PRIVATE -DSOCKET_SELECT -DLUA_USE_ROTABLE=1)
