cmake_minimum_required(VERSION 3.16)

project(sam3n_ek_lcd C ASM)

set(MCU sam3n4c)
set(CPU_FLAGS -mcpu=cortex-m3 -mthumb -g3 -Wextra -Wall)

add_executable(${PROJECT_NAME}
    src/startup_sam3n.c
    src/system.c
    src/ili9225.c
    src/humidity.c
    src/main.c
    src/bme280.c
)

target_include_directories(${PROJECT_NAME} PRIVATE include)

target_compile_definitions(${PROJECT_NAME} PRIVATE
    __SAM3N4C__
    SAM3N4C
)

target_compile_options(${PROJECT_NAME} PRIVATE
    ${CPU_FLAGS}
    -ffunction-sections
    -fdata-sections
    -fno-common
    -Wall
    -Wextra
    -Wno-unused-parameter
)

target_link_options(${PROJECT_NAME} PRIVATE
    ${CPU_FLAGS}
    -T${CMAKE_SOURCE_DIR}/ld/sam3n4c_flash.ld
    -Wl,--gc-sections
    -Wl,-Map=${PROJECT_NAME}.map
    -nostartfiles
    --specs=nano.specs
    --specs=nosys.specs
)

set_target_properties(${PROJECT_NAME} PROPERTIES
    SUFFIX ".elf"
    OUTPUT_NAME "sam3n_ek_lcd"
)

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
    COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>
    COMMENT "Generating .bin/.hex and printing size"
)
