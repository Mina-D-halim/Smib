#ifndef SMIB_BOARD_H
#define SMIB_BOARD_H

#include <stdint.h>

void board_init(void);
void board_putc(char c);
void board_puts(const char *text);
int board_getc_nonblocking(void);
uint8_t board_boot_buttons_pressed(void);
void board_trace_mark(uint32_t code);
void board_trace_detail(uint32_t detail);
void board_trace_set(uint32_t index, uint32_t value);
void board_trace_inc(uint32_t index);
void board_trace_runtime_snapshot(void);
void board_fault_record(uint32_t code);
void board_fault_record_stack(uint32_t code, const uint32_t *stacked);
void board_display_code(char left, char right);
void board_display_force_refresh(void);
void board_fault_halt(char left, char right);
void board_tick(void);
uint32_t board_millis(void);
void board_delay(volatile uint32_t loops);

#endif

