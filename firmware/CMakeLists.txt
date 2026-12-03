# GCC build of the power window controller (CI and command-line builds).
# The Keil MDK project (MDK-ARM) and the CMSIS csolution remain available for IDE use.
cmake_minimum_required(VERSION 3.22)

set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/cmake/arm-none-eabi.cmake)
project(power_window_anti_pinch C ASM)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(CUBE ${CMAKE_CURRENT_SOURCE_DIR}/STM32CubeMX/STM32F407VGTx/STM32CubeMX)
set(HAL  ${CUBE}/Drivers/STM32F4xx_HAL_Driver)
set(RTT  ${CUBE}/External_Lib/SEGGER_RTT)

set(HAL_MODULES hal hal_cortex hal_dma hal_dma_ex hal_exti hal_flash hal_flash_ex
    hal_flash_ramfunc hal_gpio hal_pwr hal_pwr_ex hal_rcc hal_rcc_ex hal_tim hal_tim_ex)
set(HAL_SOURCES "")
foreach(m ${HAL_MODULES})
    list(APPEND HAL_SOURCES ${HAL}/Src/stm32f4xx_${m}.c)
endforeach()

file(GLOB APP_SOURCES
    ${CUBE}/Src/*.c
    ${CUBE}/app/*.c
    ${CUBE}/bsw/mcal/*.c
    ${CUBE}/bsw/ecuab/*.c
    ${CUBE}/bsw/services/*.c)

add_executable(${PROJECT_NAME}.elf
    ${APP_SOURCES}
    ${HAL_SOURCES}
    ${RTT}/RTT/SEGGER_RTT.c
    ${RTT}/RTT/SEGGER_RTT_printf.c
    ${CUBE}/Drivers/CMSIS/Device/ST/STM32F4xx/Source/Templates/gcc/startup_stm32f407xx.s)

target_compile_definitions(${PROJECT_NAME}.elf PRIVATE USE_HAL_DRIVER STM32F407xx)

target_include_directories(${PROJECT_NAME}.elf PRIVATE
    ${CUBE}/Inc
    ${CUBE}/app
    ${CUBE}/bsw/mcal
    ${CUBE}/bsw/ecuab
    ${CUBE}/bsw/services
    ${HAL}/Inc
    ${CUBE}/Drivers/CMSIS/Device/ST/STM32F4xx/Include
    ${CUBE}/Drivers/CMSIS/Include
    ${RTT}/RTT
    ${RTT}/Config)

target_compile_options(${PROJECT_NAME}.elf PRIVATE
    $<$<COMPILE_LANGUAGE:C>:-Wall -Wextra -Os -g3>)

# Vendor code (ST HAL): keep -Wall, silence -Wextra noise
set_source_files_properties(${HAL_SOURCES} PROPERTIES COMPILE_OPTIONS "-Wno-unused-parameter")

target_link_options(${PROJECT_NAME}.elf PRIVATE
    -T${CMAKE_CURRENT_SOURCE_DIR}/cmake/STM32F407VGTx_FLASH.ld
    -Wl,-Map=${PROJECT_NAME}.map
    -Wl,--print-memory-usage
    -Wl,--no-warn-rwx-segments)

target_link_libraries(${PROJECT_NAME}.elf PRIVATE m)

add_custom_command(TARGET ${PROJECT_NAME}.elf POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}.elf> ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}.elf> ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}.elf>)
