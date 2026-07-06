#include "board.h"
#include "boot_proto.h"
#include "boot_state.h"
#include "eth_service.h"
#include "flash_map.h"
#include "smib_config.h"

static void apply_runtime_config(const smib_boot_decision_t *decision)
{
    smib_config_apply_persistent(decision->config.smib_id,
                                 decision->config.mac,
                                 decision->config.ip,
                                 decision->config.mask,
                                 decision->config.gateway,
                                 decision->config.dns,
                                 decision->config.node_name,
                                 decision->config.asset_number);
}

void boot_main(void)
{
#ifdef SMIB_HWTEST_BOOT_MAIN_ENTER_ONLY
    board_trace_mark(0x00000201U);
    for (;;) {
    }
#elif defined(SMIB_HWTEST_HAL_INIT_ONLY)
    board_trace_mark(0x00000140U);
    board_init();
    for (;;) {
    }
#elif defined(SMIB_HWTEST_BOARD_INIT_MINIMAL)
    board_trace_mark(0x00000201U);
    board_init();
    for (;;) {
    }
#elif defined(SMIB_HWTEST_CLOCK_CONFIG_ONLY)
    board_trace_mark(0x00000201U);
    board_init();
    for (;;) {
    }
#elif defined(SMIB_HWTEST_ETH_GPIO_ONLY) || defined(SMIB_HWTEST_ETH_CLOCKS_ONLY) || defined(SMIB_HWTEST_HAL_ETH_INIT_ONLY) || defined(SMIB_HWTEST_PHY_SCAN_ONLY) || defined(SMIB_HWTEST_HAL_ETH_START_ONLY) || defined(SMIB_HWTEST_PHY_LINK_ONLY) || defined(SMIB_HWTEST_LWIP_NETIF_ONLY) || defined(SMIB_HWTEST_UDP_BIND_ONLY) || defined(SMIB_HWTEST_UDP_RX_ONLY)
    board_trace_mark(0x00000201U);
    board_init();
    for (;;) {
    }
#else
    smib_boot_decision_t decision;

    board_trace_mark(0x00000120U);
    board_init();
    boot_state_load(&decision);
    board_trace_mark(0x00000210U);
    if (board_boot_buttons_pressed()) {
        decision.reason = SMIB_BOOT_REASON_UPDATE_REQUEST;
        boot_state_force_bootloader();
        boot_state_mark_application_invalid();
    }
    apply_runtime_config(&decision);
    board_trace_mark(0x00000220U);
    eth_service_init();
    board_trace_mark(0x00000230U);

    boot_proto_print_banner();
    boot_proto_print_memory_map();

#ifdef SMIB_SAFE_HW_TEST
    board_puts("SAFE HARDWARE TEST BUILD: application jump disabled.\n");
    board_puts("SAFE HARDWARE TEST BUILD: flash erase/write disabled.\n");
    board_puts("Bootloader mode reason: safe hardware test\n");
    board_puts("Display: FU\n");
    board_puts("Ethernet services planned: UDP 30624, TCP 30625\n");
    board_puts("Auto discovery response for hardware test:\n");
    boot_proto_print_discovery();
#else
    if (!boot_state_should_enter_bootloader(&decision)) {
        board_puts("Application image valid. Jumping to application at 0x08020000.\n");
        board_delay(200000U);
        flash_map_jump_to_application();
    }

    board_puts("Bootloader mode reason: ");
    board_puts(boot_state_reason_text(decision.reason));
    board_puts("\n");
    board_puts("Display: FU\n");
    board_puts("Ethernet services planned: UDP 30624, TCP 30625\n");
    board_puts("Auto discovery response for Renode test:\n");
    boot_proto_print_discovery();
#endif

    board_trace_mark(0x00000200U);
    for (;;) {
        boot_proto_poll_uart();
        eth_service_poll();
        board_trace_mark(0x00000240U);
        board_delay(10000U);
    }
#endif
}
