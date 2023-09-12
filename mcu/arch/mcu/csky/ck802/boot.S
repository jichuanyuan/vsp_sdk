#include <autoconf.h>
#include <board_config.h>

    .global boot_start              # EXPORT entry for gdb
    .global ResetEntry
    .global boot_restart            # EXPORT entry for main.S
    .extern MainEntry
    .text
    .align  4

ResetEntry:
    .long   boot_start
    .space  124
    .long   vec80
    .long   vec84
    .long   vec88
    .long   vec8c

boot_restart:                       # Don't move its position
    lrw     r3, boot_abs_restart
    jmp     r3

boot_start:
    lrw     r3, boot_abs_start
    jmp     r3

#--------------------------------------------------------------------------------------------------

boot_abs_start:
    psrset  ee,ie
    lrw     r3, ResetEntry          # Initialize the Vector Base Register (VBR)
    mtcr    r3, vbr

# Boot should have its seperated bss section
#ifdef CONFIG_MCU_ENABLE_BOOT_TOOL
   lrw     r5, _end_bss_
   lrw     r6, _start_bss_
   cmphs   r6, r5
   bt      boot_stack_set
   xor     r4, r4

clear_bss:
   st      r4, (r6)
   addi    r6, 4
   cmphs   r6, r5
   bf      clear_bss               # if (r6<r5)
#endif

boot_stack_set:
    lrw     r3, CONFIG_STAGE1_STACK
    mov     r14, r3

    # Call BootMain
    bsr     BootMain
    # Jump to MAIN
    lrw     r3, MainEntry
    jsr     r3

#--------------------------------------------------------------------------------------------------

boot_abs_restart:
    psrset  ee,ie
    lrw     r3, ResetEntry          # Initialize the Vector Base Register (VBR)
    mtcr    r3, vbr

    # Setup Stack
    lrw     r3, CONFIG_STAGE1_STACK
    mov     r14, r3

    # Call Boot Restart
    bsr     BootRestart
    # Jump to new MAIN
    lrw     r3, MainEntry
    jsr     r3

#--------------------------------------------------------------------------------------------------

.macro push_stack
    subi    sp, 28
    stm     r0-r3, (sp)
    stw     t0, (sp, 16)    # r12
    stw     t1, (sp, 20)    # r13
    stw     lr, (sp, 24)    # r15
.endm

.macro pop_stack
    ldm     r0-r3, (sp)
    ldw     t0, (sp, 16)    # r12
    ldw     t1, (sp, 20)    # r13
    ldw     lr, (sp, 24)    # r15
    addi    sp, 28
.endm

vec80:                      # tcim
#ifdef CONFIG_MCU_ENABLE_SPL_INTC
    push_stack
    bsr     gx_irq_handler /* exception   VSR.*/
    pop_stack
    rte
#else
    br     .
#endif

vec84:
#ifdef CONFIG_MCU_ENABLE_SPL_INTC
    push_stack
    bsr     gx_fiq_handler/* exception   VSR.*/
    pop_stack
    rte
#else
    br      .
#endif

vec88:
#if 0 //def CONFIG_GX8010NRE
    push_stack
    bsr     gx_wake_handler/* exception   VSR.*/
    pop_stack
    rte
#else
    br      .
#endif

vec8c:
    br      .

#--------------------------------------------------------------------------------------------------

//  .global BIG_TO_LITTLE
//BIG_TO_LITTLE:
//  revb    a0, a0
//  rts
//
//  .global ENDIAN_SWITCH
//ENDIAN_SWITCH:
//  revb    a0, a0
//  rts
//
//  .global ENDIAN_SWITCH16
//ENDIAN_SWITCH16:
//  revh    a0, a0
//  rts

    .end
