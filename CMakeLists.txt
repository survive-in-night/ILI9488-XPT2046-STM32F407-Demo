cmake_minimum_required(VERSION 3.20)
project(stm32f407_display_touch_demo LANGUAGES C CXX ASM)

include(FetchContent)
FetchContent_Declare(ili9488
    GIT_REPOSITORY https://github.com/survive-in-night/ILI9488-STM32F4.git
    GIT_TAG v2.0.0
    GIT_SHALLOW TRUE)
FetchContent_Declare(xpt2046
    GIT_REPOSITORY https://github.com/survive-in-night/XPT2046-STM32F4.git
    GIT_TAG v1.0.0
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(ili9488 xpt2046)

add_executable(display-touch.elf
    main.cpp
    board/Clock.cpp
    board/system_stm32f4xx.c
    board/startup_stm32f407vgtx.s)
target_link_libraries(display-touch.elf PRIVATE stm32::ili9488 stm32::xpt2046)
target_compile_options(display-touch.elf PRIVATE -Wall -Wextra -ffunction-sections -fdata-sections
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions;-fno-rtti;-fno-use-cxa-atexit>)

set(linker_script "${CMAKE_CURRENT_SOURCE_DIR}/board/STM32F407VGTX_FLASH.ld")
set_property(TARGET display-touch.elf APPEND PROPERTY LINK_DEPENDS "${linker_script}")
target_link_options(display-touch.elf PRIVATE
    "-T${linker_script}" --specs=nano.specs --specs=nosys.specs
    -Wl,--gc-sections,-Map=display-touch.map)
add_custom_command(TARGET display-touch.elf POST_BUILD
    COMMAND "${ARM_OBJCOPY}" -O binary "$<TARGET_FILE:display-touch.elf>"
            "${CMAKE_CURRENT_BINARY_DIR}/display-touch.bin"
    COMMAND "${ARM_SIZE}" "$<TARGET_FILE:display-touch.elf>"
    VERBATIM)
