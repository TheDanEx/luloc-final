include(CMakeForceCompiler)

set(CMAKE_SYSTEM_NAME Generic)

set(idf_target "esp32p4")
set(idf_path "C:/Users/DanEx/esp/v5.5.2/esp-idf")

set(RISCV_TARGETS "esp32c3" "esp32c6" "esp32p4")

if("${idf_target}" IN_LIST RISCV_TARGETS)
    set(CMAKE_SYSTEM_PROCESSOR riscv)
    set(FLAGS "-ffunction-sections -fdata-sections" CACHE STRING "" FORCE)
else()
    set(CMAKE_SYSTEM_PROCESSOR xtensa)
    set(FLAGS "-mlongcalls -ffunction-sections -fdata-sections" CACHE STRING "" FORCE)
endif()

set(CMAKE_CROSSCOMPILING 1)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(PLATFORM_NAME "LwIP")

set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)

set(CMAKE_C_COMPILER D:/ESP32/TOOLS/tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin/riscv32-esp-elf-gcc.exe)
set(CMAKE_CXX_COMPILER D:/ESP32/TOOLS/tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin/riscv32-esp-elf-g++.exe)

set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -march=rv32imafc_zicsr_zifencei_xesploop_xespv -mabi=ilp32f  ${FLAGS} ${IDF_INCLUDES}")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -march=rv32imafc_zicsr_zifencei_xesploop_xespv -mabi=ilp32f  -fno-exceptions -fno-rtti ${FLAGS} ${IDF_INCLUDES}")

add_compile_definitions(ESP_PLATFORM LWIP_IPV4 LWIP_IPV6 PLATFORM_NAME_FREERTOS)

include_directories(
        "D:/Bibliotecas/Repos/UJI-Robotics/luloc-final/01-firmware/micro_ros_bridge/examples/esp_p4_ptp_telemetry/build"
        ${idf_path}/components/soc/${idf_target}/include
    )
