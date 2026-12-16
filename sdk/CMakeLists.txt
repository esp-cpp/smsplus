# Master System / Game Gear (SMS Plus) as emulator-SDK cores: sms.core and
# gg.core (the same emulator, started as either console, each with its own
# picture size and save files: _sms.sav, _gg.sav), which run on any firmware
# with the SDK (esp-cpp/emu-sdk). The port's own glue (../port, written for
# the firmwares' BoxEmu) builds unchanged on emu-sdk's compat layer (COMPAT).
#
#   cmake -S sdk -B build-sdk -G Ninja -DEMU_SDK_DIR=<emu-sdk> \
#         -DCMAKE_TOOLCHAIN_FILE=<emu-sdk>/cmake/toolchain-<chip>.cmake
#   cmake --build build-sdk        # -> build-sdk/sms.core, build-sdk/gg.core
cmake_minimum_required(VERSION 3.20)
project(sms-core C CXX ASM)

if(NOT EMU_SDK_DIR)
  message(FATAL_ERROR "-DEMU_SDK_DIR=<the emu-sdk checkout>")
endif()
include("${EMU_SDK_DIR}/cmake/emu_core.cmake")

set(P "${CMAKE_CURRENT_LIST_DIR}/..")
set(SP "${P}/smsplus")
file(GLOB core_sources "${SP}/*.c" "${SP}/cpu/*.c" "${SP}/sound/*.c")
execute_process(COMMAND git describe --always --dirty --tags WORKING_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
                OUTPUT_VARIABLE version OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)

foreach(console sms gg)
  emu_sdk_add_core(${console}
    VERSION "${version}"
    COMPAT
    SOURCES ${core_sources} "${P}/port/sms.cpp" "${CMAKE_CURRENT_LIST_DIR}/sms_core.cpp"
    INCLUDE_DIRS "${P}/port/include" "${P}" "${SP}" "${SP}/cpu" "${SP}/sound"
    # (as the firmwares build it)
    DEFINITIONS "SMS_CORE_VERSION=\"${version}\"" "SMS_CORE_NAME=\"${console}\"" LSB_FIRST=1
                $<$<STREQUAL:${console},gg>:SMS_CORE_GG=1>
    # (-include stdint.h: the core's headers rely on ESP-IDF's to bring it)
    OPTIONS -O2 -include stdint.h -Wno-unused-const-variable -Wno-error=sizeof-pointer-memaccess
            $<$<COMPILE_LANGUAGE:C>:-std=gnu17> $<$<COMPILE_LANGUAGE:C>:-Wno-discarded-qualifiers>
            $<$<COMPILE_LANGUAGE:C>:-Wno-error=address-of-packed-member>)
endforeach()
