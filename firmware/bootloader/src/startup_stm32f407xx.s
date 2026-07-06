.syntax unified
.cpu cortex-m4
.thumb

.global g_pfnVectors
.global Reset_Handler
.type Reset_Handler, %function

.extern boot_main
.extern SystemInit
.extern NMI_Handler
.extern HardFault_Handler
.extern MemManage_Handler
.extern BusFault_Handler
.extern UsageFault_Handler
.extern SVC_Handler
.extern DebugMon_Handler
.extern PendSV_Handler
.extern SysTick_Handler
.extern Default_Handler

.section .isr_vector,"a",%progbits
.type g_pfnVectors, %object
.size g_pfnVectors, .-g_pfnVectors
g_pfnVectors:
  .word _estack
  .word Reset_Handler + 1
  .word NMI_Handler
  .word HardFault_Handler
  .word MemManage_Handler
  .word BusFault_Handler
  .word UsageFault_Handler
  .word 0
  .word 0
  .word 0
  .word 0
  .word SVC_Handler
  .word DebugMon_Handler
  .word 0
  .word PendSV_Handler
  .word SysTick_Handler

.section .text.Reset_Handler,"ax",%progbits
.thumb_func
Reset_Handler:
#ifdef SMIB_HWTEST_RESET_TRACE_ONLY
  ldr r0, =0x20000000
  ldr r1, =0x534D4942
  str r1, [r0, #0]
  movs r1, #1
  str r1, [r0, #4]
  ldr r1, =0x00000100
  str r1, [r0, #8]
  ldr r1, =0x52455354
  str r1, [r0, #12]
reset_trace_only_hang:
  b reset_trace_only_hang
#elif defined(SMIB_HWTEST_SYSTEMINIT_ONLY)
  ldr r0, =0x20000000
  ldr r1, =0x534D4942
  str r1, [r0, #0]
  movs r1, #1
  str r1, [r0, #4]
  ldr r1, =0x00000100
  str r1, [r0, #8]
  ldr r1, =0x52455354
  str r1, [r0, #12]
  ldr r1, =0x00000110
  str r1, [r0, #8]
  bl SystemInit
  ldr r0, =0x20000000
  ldr r1, =0x00000111
  str r1, [r0, #8]
systeminit_only_hang:
  b systeminit_only_hang
#elif defined(SMIB_HWTEST_DATA_BSS_ONLY)
  ldr r0, =0x20000000
  ldr r1, =0x534D4942
  str r1, [r0, #0]
  movs r1, #1
  str r1, [r0, #4]
  ldr r1, =0x00000100
  str r1, [r0, #8]
  ldr r1, =0x52455354
  str r1, [r0, #12]
  ldr r1, =0x00000110
  str r1, [r0, #8]
  bl SystemInit
  ldr r0, =0x20000000
  ldr r1, =0x00000111
  str r1, [r0, #8]
  ldr r1, =0x00000120
  str r1, [r0, #8]
  ldr r0, =_sidata
  ldr r1, =_sdata
  ldr r2, =_edata
data_bss_copy_data:
  cmp r1, r2
  bcc data_bss_copy_word
  b data_bss_copy_done
data_bss_copy_word:
  ldr r3, [r0], #4
  str r3, [r1], #4
  b data_bss_copy_data
data_bss_copy_done:
  ldr r0, =0x20000000
  ldr r1, =0x00000121
  str r1, [r0, #8]
  ldr r1, =0x00000130
  str r1, [r0, #8]
  ldr r0, =_sbss
  ldr r1, =_ebss
  movs r2, #0
data_bss_zero_loop:
  cmp r0, r1
  bcc data_bss_zero_word
  b data_bss_zero_done
data_bss_zero_word:
  str r2, [r0], #4
  b data_bss_zero_loop
data_bss_zero_done:
  ldr r0, =0x20000000
  ldr r1, =0x00000131
  str r1, [r0, #8]
data_bss_only_hang:
  b data_bss_only_hang
#elif defined(SMIB_HWTEST_BOOT_MAIN_ENTER_ONLY)
  ldr r0, =0x20000000
  ldr r1, =0x534D4942
  str r1, [r0, #0]
  movs r1, #1
  str r1, [r0, #4]
  ldr r1, =0x00000100
  str r1, [r0, #8]
  ldr r1, =0x52455354
  str r1, [r0, #12]
  ldr r1, =0x00000110
  str r1, [r0, #8]
  bl SystemInit
  ldr r0, =0x20000000
  ldr r1, =0x00000111
  str r1, [r0, #8]
  ldr r1, =0x00000120
  str r1, [r0, #8]
  ldr r0, =_sidata
  ldr r1, =_sdata
  ldr r2, =_edata
bootmain_copy_data:
  cmp r1, r2
  bcc bootmain_copy_word
  b bootmain_copy_done
bootmain_copy_word:
  ldr r3, [r0], #4
  str r3, [r1], #4
  b bootmain_copy_data
bootmain_copy_done:
  ldr r0, =0x20000000
  ldr r1, =0x00000121
  str r1, [r0, #8]
  ldr r1, =0x00000130
  str r1, [r0, #8]
  ldr r0, =_sbss
  ldr r1, =_ebss
  movs r2, #0
bootmain_zero_loop:
  cmp r0, r1
  bcc bootmain_zero_word
  b bootmain_zero_done
bootmain_zero_word:
  str r2, [r0], #4
  b bootmain_zero_loop
bootmain_zero_done:
  ldr r0, =0x20000000
  ldr r1, =0x00000131
  str r1, [r0, #8]
  bl boot_main
bootmain_enter_only_hang:
  b bootmain_enter_only_hang
#else
  ldr r0, =0x20000000
  ldr r1, =0x534D4942
  str r1, [r0, #0]
  movs r1, #1
  str r1, [r0, #4]
  ldr r1, =0x00000100
  str r1, [r0, #8]
  movs r1, #0
  str r1, [r0, #12]
  str r1, [r0, #16]
  ldr r1, =0x00000110
  str r1, [r0, #8]
  bl SystemInit
  ldr r0, =_sidata
  ldr r1, =_sdata
  ldr r2, =_edata
copy_data:
  cmp r1, r2
  bcc copy_data_word
  b zero_bss
copy_data_word:
  ldr r3, [r0], #4
  str r3, [r1], #4
  b copy_data
zero_bss:
  ldr r0, =_sbss
  ldr r1, =_ebss
  movs r2, #0
zero_bss_loop:
  cmp r0, r1
  bcc zero_bss_word
  b call_main
zero_bss_word:
  str r2, [r0], #4
  b zero_bss_loop
call_main:
  bl boot_main
hang:
  b hang
#endif

.section .text.Default_Handler,"ax",%progbits
Default_Handler:
  b Default_Handler
