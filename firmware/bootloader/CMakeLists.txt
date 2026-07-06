set(STM32CUBE_F4_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../vendor/STM32CubeF4")
set(STM32_HAL_DIR "${STM32CUBE_F4_ROOT}/Drivers/STM32F4xx_HAL_Driver")
set(STM32_CMSIS_DEVICE_DIR "${STM32CUBE_F4_ROOT}/Drivers/CMSIS/Device/ST/STM32F4xx")
set(STM32_CMSIS_CORE_DIR "${STM32CUBE_F4_ROOT}/Drivers/CMSIS/Include")
set(LWIP_DIR "${STM32CUBE_F4_ROOT}/Middlewares/Third_Party/LwIP")

set(SMIB_BOOTLOADER_SOURCES
    src/startup_stm32f407xx.s
    src/boot_main.c
    src/board.c
    src/boot_proto.c
    src/eth_service.c
    src/smib_lwipif.c
    src/udp_browse_service.c
    src/tcp_command_server.c
    src/smib_config.c
    src/boot_state.c
    src/flash_map.c
    src/stm32f4xx_it.c
    ${STM32_CMSIS_DEVICE_DIR}/Source/Templates/system_stm32f4xx.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_cortex.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_gpio.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_rcc.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_rcc_ex.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_pwr.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_flash.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_flash_ex.c
    ${STM32_HAL_DIR}/Src/stm32f4xx_hal_eth.c
    ${LWIP_DIR}/src/core/def.c
    ${LWIP_DIR}/src/core/inet_chksum.c
    ${LWIP_DIR}/src/core/init.c
    ${LWIP_DIR}/src/core/ip.c
    ${LWIP_DIR}/src/core/mem.c
    ${LWIP_DIR}/src/core/memp.c
    ${LWIP_DIR}/src/core/netif.c
    ${LWIP_DIR}/src/core/pbuf.c
    ${LWIP_DIR}/src/core/raw.c
    ${LWIP_DIR}/src/core/stats.c
    ${LWIP_DIR}/src/core/sys.c
    ${LWIP_DIR}/src/core/timeouts.c
    ${LWIP_DIR}/src/core/udp.c
    ${LWIP_DIR}/src/core/ipv4/etharp.c
    ${LWIP_DIR}/src/core/ipv4/icmp.c
    ${LWIP_DIR}/src/core/ipv4/ip4.c
    ${LWIP_DIR}/src/core/ipv4/ip4_addr.c
    ${LWIP_DIR}/src/core/ipv4/ip4_frag.c
    ${LWIP_DIR}/src/netif/ethernet.c
)

set(SMIB_BOOTLOADER_INCLUDES
    include
    ${STM32_HAL_DIR}/Inc
    ${STM32_CMSIS_DEVICE_DIR}/Include
    ${STM32_CMSIS_CORE_DIR}
    ${LWIP_DIR}/src/include
)

function(configure_smib_bootloader target_name output_name)
    set_target_properties(${target_name} PROPERTIES OUTPUT_NAME "${output_name}.elf")
    target_include_directories(${target_name} PRIVATE ${SMIB_BOOTLOADER_INCLUDES})
    target_compile_definitions(${target_name} PRIVATE STM32F407VET6 STM32F407xx USE_HAL_DRIVER SMIB_BOOTLOADER)
    target_link_options(${target_name} PRIVATE "-T${CMAKE_CURRENT_SOURCE_DIR}/STM32F407VETx_BOOT.ld" "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${output_name}.map")

    add_custom_command(TARGET ${target_name} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${target_name}> ${CMAKE_CURRENT_BINARY_DIR}/${output_name}.bin
        COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${target_name}> ${CMAKE_CURRENT_BINARY_DIR}/${output_name}.hex
    )
endfunction()

add_executable(smib_bootloader ${SMIB_BOOTLOADER_SOURCES})
configure_smib_bootloader(smib_bootloader smib_bootloader)

add_executable(smib_bootloader_hwtest ${SMIB_BOOTLOADER_SOURCES})
target_compile_definitions(smib_bootloader_hwtest PRIVATE SMIB_SAFE_HW_TEST SMIB_HWTEST_UDP_RX_ONLY)
configure_smib_bootloader(smib_bootloader_hwtest smib_bootloader_hwtest)
