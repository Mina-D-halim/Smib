#include "stm32f4xx_hal.h"
#include "board.h"

void SysTick_Handler(void)
{
    HAL_IncTick();
    board_tick();
}

void Error_Handler(void)
{
    board_fault_record(0x0000E000U);
    board_fault_halt('E', 'r');
}

void NMI_Handler(void)
{
    board_fault_record(0x0000E001U);
    board_fault_halt('N', 'I');
}

void fault_record_stack_and_halt(uint32_t code, const uint32_t *stacked)
{
    board_fault_record_stack(code, stacked);
    switch (code) {
    case 0x0000E002U:
        board_fault_halt('H', 'F');
        break;
    case 0x0000E003U:
        board_fault_halt('M', 'F');
        break;
    case 0x0000E004U:
        board_fault_halt('B', 'F');
        break;
    case 0x0000E005U:
        board_fault_halt('U', 'F');
        break;
    default:
        board_fault_halt('F', 't');
        break;
    }
}

__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r1, msp\n"
        "mrsne r1, psp\n"
        "ldr r0, =0x0000E002\n"
        "b fault_record_stack_and_halt\n");
}

__attribute__((naked)) void MemManage_Handler(void)
{
    __asm volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r1, msp\n"
        "mrsne r1, psp\n"
        "ldr r0, =0x0000E003\n"
        "b fault_record_stack_and_halt\n");
}

__attribute__((naked)) void BusFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r1, msp\n"
        "mrsne r1, psp\n"
        "ldr r0, =0x0000E004\n"
        "b fault_record_stack_and_halt\n");
}

__attribute__((naked)) void UsageFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4\n"
        "ite eq\n"
        "mrseq r1, msp\n"
        "mrsne r1, psp\n"
        "ldr r0, =0x0000E005\n"
        "b fault_record_stack_and_halt\n");
}

#if 0
void HardFault_Handler_old(void)
{
    board_fault_record(0x0000E002U);
    board_fault_halt('H', 'F');
}

void MemManage_Handler_old(void)
{
    board_fault_record(0x0000E003U);
    board_fault_halt('M', 'F');
}

void BusFault_Handler_old(void)
{
    board_fault_record(0x0000E004U);
    board_fault_halt('B', 'F');
}

void UsageFault_Handler_old(void)
{
    board_fault_record(0x0000E005U);
    board_fault_halt('U', 'F');
}
#endif

void SVC_Handler(void)
{
    board_fault_halt('S', 'V');
}

void DebugMon_Handler(void)
{
    board_fault_halt('D', 'M');
}

void PendSV_Handler(void)
{
    board_fault_halt('P', 'S');
}
