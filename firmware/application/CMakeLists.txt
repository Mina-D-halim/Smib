add_executable(smib_app_dummy
    src/startup_stm32f407xx.s
    src/app_main.c
    src/app_board.c
)

set_target_properties(smib_app_dummy PROPERTIES OUTPUT_NAME "smib_app_dummy.elf")
target_include_directories(smib_app_dummy PRIVATE include)
target_compile_definitions(smib_app_dummy PRIVATE STM32F407VET6 SMIB_APPLICATION)
target_link_options(smib_app_dummy PRIVATE "-T${CMAKE_CURRENT_SOURCE_DIR}/STM32F407VETx_APP.ld" "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/smib_app_dummy.map")

add_custom_command(TARGET smib_app_dummy POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:smib_app_dummy> ${CMAKE_CURRENT_BINARY_DIR}/smib_app_dummy.bin
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:smib_app_dummy> ${CMAKE_CURRENT_BINARY_DIR}/smib_app_dummy.hex
)

