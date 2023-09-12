#include <autoconf.h>
#include <board_config.h>

    .global MainEntry
    .extern main
    .extern boot_restart
    .text
    .align  4

MainEntry:
    br      main_start
    .space  2
    .rept   31
    .long   sys_exception
    .endr

    .long   vec80
    .long   vec84
    .long   vec88
    .long   vec8c

    .ascii MCU_VERSION

    .align 4
main_start:
    lrw     r3, main_abs_start
    jmp     r3

#--------------------------------------------------------------------------------------------------

main_abs_start:
    psrset  ee,ie
    lrw     r3, MainEntry           # Initialize the Vector Base Register (VBR)
    mtcr    r3, vbr

#ifndef CONFIG_MCU_ENABLE_BOOT_TOOL
    # Clear bss
    lrw     r5, _end_bss_
    lrw     r6, _start_bss_
    cmphs   r6, r5
    bt      main_stack_set
    xor     r4, r4

clear_bss:
    st      r4, (r6)
    addi    r6, 4
    cmphs   r6, r5
    bf      clear_bss               # if (r6<r5)
#endif

main_stack_set:
    lrw     r3, CONFIG_STAGE2_STACK
    mov     r14, r3

    lrw     r5, main
    jsr     r5

    lrw     r5, boot_restart
    jmp     r5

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

sys_exception:
    br .

vec80:                      #  tcim
    push_stack
    bsr     gx_irq_handler  /* exception   VSR.*/
    pop_stack
    rte

vec84:
    push_stack
    bsr     gx_fiq_handler  /* exception   VSR.*/
    pop_stack
    rte

vec88:
    push_stack
    bsr     gx_wake_handler /* exception   VSR.*/
    pop_stack
    rte

vec8c:
    br      .

#--------------------------------------------------------------------------------------------------

    .global BIG_TO_LITTLE
BIG_TO_LITTLE:
    revb    a0, a0
    rts

    .global ENDIAN_SWITCH
ENDIAN_SWITCH:
    revb    a0, a0
    rts

    .global ENDIAN_SWITCH16
ENDIAN_SWITCH16:
    revh    a0, a0
    rts

    .end
