cmake_minimum_required(VERSION 3.25)
project(stm8_foundation LANGUAGES C)

option(BUILD_FIRMWARE "Build the STM8 firmware instead of host tests" OFF)

add_library(application OBJECT EXCLUDE_FROM_ALL src/app/counter.c src/app/controller.c src/app/validation.c
    src/platform/stm8/stm8l_baud.c)
target_include_directories(application PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
add_library(sensor_core STATIC src/app/identity.c src/app/packet.c src/app/inputs.c src/app/sensor.c src/app/radio.c
    src/app/sensor_app.c)
target_include_directories(sensor_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")

if(BUILD_FIRMWARE)
    if(NOT CMAKE_C_COMPILER_ID STREQUAL "SDCC")
        message(FATAL_ERROR "Use the firmware preset with the STM8 SDCC toolchain")
    endif()
    if(NOT CMAKE_BUILD_TYPE)
        set(CMAKE_BUILD_TYPE Release CACHE STRING "Release production or Debug validation" FORCE)
    endif()
    if(NOT CMAKE_BUILD_TYPE MATCHES "^(Release|Debug)$")
        message(FATAL_ERROR "Firmware supports only Release (production) and Debug (validation)")
    endif()
    set(CMAKE_AR "${STM8_SDAR}")
    find_program(STM8_HOST_PYTHON python3 REQUIRED)
    find_program(STM8_SDAS sdasstm8 REQUIRED)
    set(CMAKE_C_CREATE_STATIC_LIBRARY
        "\"${STM8_HOST_PYTHON}\" \"${CMAKE_CURRENT_SOURCE_DIR}/tools/archive_stm8.py\" --archiver <CMAKE_AR> --assembler \"${STM8_SDAS}\" <TARGET> <OBJECTS>")
    add_library(stm8l_drivers STATIC
        third_party/stm8l/src/stm8l15x_adc.c
        third_party/stm8l/src/stm8l15x_beep.c
        third_party/stm8l/src/stm8l15x_clk.c
        third_party/stm8l/src/stm8l15x_dma.c
        third_party/stm8l/src/stm8l15x_exti.c
        third_party/stm8l/src/stm8l15x_flash.c
        third_party/stm8l/src/stm8l15x_flash_ram.c
        third_party/stm8l/src/stm8l15x_gpio.c
        third_party/stm8l/src/stm8l15x_i2c.c
        third_party/stm8l/src/stm8l15x_irtim.c
        third_party/stm8l/src/stm8l15x_itc.c
        third_party/stm8l/src/stm8l15x_iwdg.c
        third_party/stm8l/src/stm8l15x_pwr.c
        third_party/stm8l/src/stm8l15x_rst.c
        third_party/stm8l/src/stm8l15x_rtc.c
        third_party/stm8l/src/stm8l15x_spi.c
        third_party/stm8l/src/stm8l15x_syscfg.c
        third_party/stm8l/src/stm8l15x_tim2.c
        third_party/stm8l/src/stm8l15x_tim3.c
        third_party/stm8l/src/stm8l15x_tim4.c
        third_party/stm8l/src/stm8l15x_usart.c
        third_party/stm8l/src/stm8l15x_wfe.c
        third_party/stm8l/src/stm8l15x_wwdg.c)
    target_sources(stm8l_drivers PRIVATE src/platform/stm8/flash_ram.c
        src/platform/stm8/stm8l_baud.c)
    get_target_property(STM8_DRIVER_SOURCES stm8l_drivers SOURCES)
    set_property(SOURCE ${STM8_DRIVER_SOURCES} APPEND PROPERTY OBJECT_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/tools/archive_stm8.py")
    target_include_directories(stm8l_drivers PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stm8l/inc"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/stm8")
    target_compile_definitions(stm8l_drivers PUBLIC STM8L05X_LD_VL)
    add_executable(firmware src/main.c src/platform/stm8/uid.c src/platform/stm8/sensor_spi.c
        src/platform/stm8/sensor_board.c src/platform/stm8/sensor_events.c)
    target_include_directories(firmware PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(firmware PRIVATE sensor_core stm8l_drivers)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_definitions(firmware PRIVATE STM8_UART_ENABLED=1)
        target_compile_definitions(sensor_core PRIVATE STM8_UART_ENABLED=1)
        target_sources(firmware PRIVATE src/platform/debug/sensor_battery.c src/platform/stm8/output.c
            src/platform/stm8/uart.c src/app/validation_service.c src/app/validation_log.c)
        target_link_libraries(firmware PRIVATE application)
    else()
        target_compile_definitions(firmware PRIVATE STM8_UART_ENABLED=0)
        target_compile_definitions(sensor_core PRIVATE STM8_UART_ENABLED=0)
        target_sources(firmware PRIVATE src/platform/stm8/sensor_battery.c)
    endif()
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/firmware-profile.json"
        CONTENT "{\"profile\":\"${CMAKE_BUILD_TYPE}\",\"uart_enabled\":$<IF:$<STREQUAL:${CMAKE_BUILD_TYPE},Debug>,true,false>}\n")
    add_executable(stm8l_archive_probe EXCLUDE_FROM_ALL
        tests/support/stm8l_archive.c)
    target_link_libraries(stm8l_archive_probe PRIVATE stm8l_drivers)
    add_executable(window_sensor_link_probe EXCLUDE_FROM_ALL
        tests/support/window_sensor_link.c src/platform/stm8/sensor_spi.c
        src/platform/stm8/uid.c src/platform/stm8/sensor_board.c
        src/platform/stm8/sensor_events.c)
    target_include_directories(window_sensor_link_probe PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include")
    target_link_libraries(window_sensor_link_probe PRIVATE sensor_core stm8l_drivers)
    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        target_compile_definitions(window_sensor_link_probe PRIVATE STM8_UART_ENABLED=1)
        target_sources(window_sensor_link_probe PRIVATE src/platform/debug/sensor_battery.c
            src/platform/stm8/output.c
            src/platform/stm8/uart.c src/app/validation_service.c)
        target_link_libraries(window_sensor_link_probe PRIVATE application)
    else()
        target_compile_definitions(window_sensor_link_probe PRIVATE STM8_UART_ENABLED=0)
        target_sources(window_sensor_link_probe PRIVATE src/platform/stm8/sensor_battery.c)
    endif()
    option(STM8_FLASH_RAM "Enable RAM-linked Flash operations in the firmware" OFF)
    if(STM8_FLASH_RAM)
        target_link_options(firmware PRIVATE "-Wl-bRAMCODE=0x0100")
    endif()
    add_custom_command(TARGET firmware POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy "$<TARGET_FILE:firmware>"
            "${CMAKE_CURRENT_BINARY_DIR}/firmware-raw.ihx"
        COMMAND "${STM8_HOST_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/pack_stm8l_ram.py"
            "${CMAKE_CURRENT_BINARY_DIR}/firmware-raw.ihx"
            --map "${CMAKE_CURRENT_BINARY_DIR}/firmware.map"
            --output "$<TARGET_FILE:firmware>"
        VERBATIM)
    add_custom_target(check_stm8l_drivers
        COMMAND "${STM8_HOST_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_stm8l_drivers.py"
            --build-dir "${CMAKE_CURRENT_BINARY_DIR}"
            --output-root "${CMAKE_CURRENT_SOURCE_DIR}/build/evidence"
        DEPENDS stm8l_drivers
        USES_TERMINAL)
    add_custom_target(check_stm8l_ram
        COMMAND "${STM8_HOST_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/check_stm8l_ram.py"
            --build-dir "${CMAKE_CURRENT_BINARY_DIR}"
            --output-root "${CMAKE_CURRENT_SOURCE_DIR}/build/evidence"
        DEPENDS stm8l_drivers
        USES_TERMINAL)
else()
    if(CMAKE_CROSSCOMPILING OR CMAKE_C_COMPILER_ID STREQUAL "SDCC")
        message(FATAL_ERROR "Host tests require a native compiler and a separate build directory")
    endif()
    set(CMAKE_C_STANDARD 99)
    set(CMAKE_C_STANDARD_REQUIRED ON)
    set(CMAKE_C_EXTENSIONS OFF)
    set_target_properties(application PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(application PRIVATE -Wall -Wextra -Werror -pedantic)
    set_target_properties(sensor_core PROPERTIES C_STANDARD 99 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    target_compile_options(sensor_core PRIVATE -Wall -Wextra -Werror -pedantic)
    enable_testing()
    add_subdirectory(tests)
endif()