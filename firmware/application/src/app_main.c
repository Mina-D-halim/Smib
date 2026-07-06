#include "app_board.h"

void app_main(void)
{
    app_board_init();
    app_board_puts("\nSMIB dummy application\n");
    app_board_puts("App.ID: E2SUF4_JSMIB\n");
    app_board_puts("Version: 1.7\n");
    for (;;) {
    }
}
