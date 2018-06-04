#include <autoconf.h>
#include <board_config.h>

	.global stage1_start            # EXPORT entry for gdb
	.global ResetEntry
    .extern MainEntry
	.text
	.align  4

ResetEntry:
#ifdef CONFIG_GX8010NRE
	.long     stage1_start
#else
	br        stage1_start
	.space  2
#endif
	.space  124
	.long   vec80
	.long   vec84
	.long   vec88
	.long   vec8c

stage1_start:
	lrw	r3, stage1_abs_start
	jmp	r3

stage1_abs_start:
	psrset  ee,ie
	lrw     r3, ResetEntry          # Initialize the Vector Base Register (VBR)
	mtcr    r3, vbr

	# Clear bss
	lrw     r5, _end_bss_
	lrw     r6, _start_bss_
	cmphs   r6, r5
	bt      stage1_stack_set
	xor     r4, r4

clear_bss:
	st      r4, (r6)
	addi    r6, 4
	cmphs   r6, r5
	bf      clear_bss               # if (r6<r5)

stage1_stack_set:
	lrw     r3, CONFIG_STAGE1_STACK
	mov     r14, r3

stage1_init:
	bsr     spl_board_init_r

    lrw     r3, MainEntry
    jsr     r3

//stage2_stack_set:
//	lrw     r3, CONFIG_STAGE2_STACK
//	mov     r14, r3
//
//	
//	lrw     r5, main
//	jsr     r5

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

vec80:                      #  tcim
#if 0 //CONFIG_GX_INTC
	push_stack
	bsr     gx_irq_handler /* exception   VSR.*/
	pop_stack
	rte
#else
	br     .
#endif

vec84:
#if 0 //def CONFIG_GX_INTC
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

//	.global BIG_TO_LITTLE
//BIG_TO_LITTLE:
//	revb    a0, a0
//	rts
//
//	.global ENDIAN_SWITCH
//ENDIAN_SWITCH:
//	revb    a0, a0
//	rts
//
//	.global ENDIAN_SWITCH16
//ENDIAN_SWITCH16:
//	revh    a0, a0
//	rts

	.end
