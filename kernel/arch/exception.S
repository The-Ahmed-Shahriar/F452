// ARM64 Exception Vector Table
// Reference: ARM Architecture Reference Manual, Section D1.10
//
// Structure: 2KB total, 16 entries × 128 bytes each, aligned to 2KB boundary.
// Layout: 4 routing groups × 4 exception types (Sync, IRQ, FIQ, SError).
// Offsets: 0x000 SP0 | 0x200 SPx | 0x400 Lower EL AArch64 (SVC) | 0x600 Lower EL AArch32.
// Entry 5 (0x280): Current EL SPx IRQ → irq_handler.
// Entry 8 (0x400): SVC from EL0 → svc_handler; all others → dummy_handler.


// useful for breakpoint debugging this assembly code (defined in system/devices/uart.cc)
.extern uart_debug_asm

// trap-frame offset for every register it can store
#include "trapframe.h"
// request trap frame address location from scheduler/task slab
.extern get_active_trapframe


// ============================================================
// GPR save/restore macros (shared by IRQ and other handlers)
// ============================================================

// SVC-specific: adhere to trap frame structure diefined in trapframe.h.
//   [sp+0..247] GPRs;
//   [sp+248..255] SP_EL0;
//   [sp+256..263] ELR_EL1;
//   [sp+264..271] SPSR_EL1;
//   [sp+272..287] Q0; (floating point register)
// 
// Use so that an IRQ during SVC does not overwrite user's ELR/SPSR/SP_EL0.
.macro save_trap_frame
	// store all registers on kernel stack first
	sub sp, sp, #_TF_SIZE

    // save all GPRs into kernel stack first
    stp x0,  x1,  [sp, #_TF_X0]
    stp x2,  x3,  [sp, #_TF_X2]
    stp x4,  x5,  [sp, #_TF_X4]
    stp x6,  x7,  [sp, #_TF_X6]
    stp x8,  x9,  [sp, #_TF_X8]
    stp x10, x11, [sp, #_TF_X10]
    stp x12, x13, [sp, #_TF_X12]
    stp x14, x15, [sp, #_TF_X14]
    stp x16, x17, [sp, #_TF_X16]
    stp x18, x19, [sp, #_TF_X18]
    stp x20, x21, [sp, #_TF_X20]
    stp x22, x23, [sp, #_TF_X22]
    stp x24, x25, [sp, #_TF_X24]
    stp x26, x27, [sp, #_TF_X26]
    stp x28, x29, [sp, #_TF_X28]
    str x30,      [sp, #_TF_X30]

	// request trapframe address for active task in kernel
	bl get_active_trapframe
	// x0 == &active_td->trap;

	// use x1 and x2 to transport all GPR registers from kernel stack to trap frame
	ldp x1,  x2,  [sp, #_TF_X0]
	stp x1,  x2,  [x0, #_TF_X0]
	ldp x1,  x2,  [sp, #_TF_X2]
	stp x1,  x2,  [x0, #_TF_X2]
	ldp x1,  x2,  [sp, #_TF_X4]
	stp x1,  x2,  [x0, #_TF_X4]
	ldp x1,  x2,  [sp, #_TF_X6]
	stp x1,  x2,  [x0, #_TF_X6]
	ldp x1,  x2,  [sp, #_TF_X8]
	stp x1,  x2,  [x0, #_TF_X8]
	ldp x1,  x2,  [sp, #_TF_X10]
	stp x1,  x2,  [x0, #_TF_X10]
	ldp x1,  x2,  [sp, #_TF_X12]
	stp x1,  x2,  [x0, #_TF_X12]
	ldp x1,  x2,  [sp, #_TF_X14]
	stp x1,  x2,  [x0, #_TF_X14]
	ldp x1,  x2,  [sp, #_TF_X16]
	stp x1,  x2,  [x0, #_TF_X16]
	ldp x1,  x2,  [sp, #_TF_X18]
	stp x1,  x2,  [x0, #_TF_X18]
	ldp x1,  x2,  [sp, #_TF_X20]
	stp x1,  x2,  [x0, #_TF_X20]
	ldp x1,  x2,  [sp, #_TF_X22]
	stp x1,  x2,  [x0, #_TF_X22]
	ldp x1,  x2,  [sp, #_TF_X24]
	stp x1,  x2,  [x0, #_TF_X24]
	ldp x1,  x2,  [sp, #_TF_X26]
	stp x1,  x2,  [x0, #_TF_X26]
	ldp x1,  x2,  [sp, #_TF_X28]
	stp x1,  x2,  [x0, #_TF_X28]
	ldr x1,       [sp, #_TF_X30]
	str x1,       [x0, #_TF_X30]

	// free the temporary kernel stack usage
	add sp, sp, #_TF_SIZE

    // use x1 to save special program state registers (to trapframe, x0)
	mrs x1, sp_el0
	str x1, [x0, #_TF_SP_EL0]
	mrs x1, elr_el1
	str x1, [x0, #_TF_ELR_EL1]
	mrs x1, spsr_el1
	str x1, [x0, #_TF_SPSR_EL1]

	// save the q0 128-bit floating point register
	str q0, [x0, #_TF_Q0]

	// restore x0 with original value for any parameters (syscall)
	ldr x0, [x0, #_TF_X0]
.endm

.macro load_trap_frame
	// request trapframe address for next active task
	bl get_active_trapframe
	// x0 == &next_active_td->trap;

	// load the q0 128-bit floating point register back
	ldr q0, [x0, #_TF_Q0]

	// use x1 to load special program state registers (fron trapframe, x0)
	ldr x1, [x0, #_TF_SP_EL0]
	msr sp_el0, x1
	ldr x1, [x0, #_TF_ELR_EL1]
	msr elr_el1, x1
	ldr x1, [x0, #_TF_SPSR_EL1]
	msr spsr_el1, x1
	isb

	// use x0 to load all gprs in reverse order, to include itself at the end
    ldr x30,      [x0, #_TF_X30]
    ldp x28, x29, [x0, #_TF_X28]
    ldp x26, x27, [x0, #_TF_X26]
    ldp x24, x25, [x0, #_TF_X24]
    ldp x22, x23, [x0, #_TF_X22]
    ldp x20, x21, [x0, #_TF_X20]
    ldp x18, x19, [x0, #_TF_X18]
    ldp x16, x17, [x0, #_TF_X16]
    ldp x14, x15, [x0, #_TF_X14]
    ldp x12, x13, [x0, #_TF_X12]
    ldp x10, x11, [x0, #_TF_X10]
    ldp x8,  x9,  [x0, #_TF_X8]
    ldp x6,  x7,  [x0, #_TF_X6]
    ldp x4,  x5,  [x0, #_TF_X4]
    ldp x2,  x3,  [x0, #_TF_X2]
	ldp x0,  x1,  [x0, #_TF_X0]
.endm


// ========================== //
// === Exception Handlers === //
// ========================== //

// Detect any data abort faults, return otherwise to linked address
// fault_handler:
// 	ret
// 	mrs x0, esr_el1
// 	lsr x1, x0, #26		// EC

// 	cmp x1, #0x24		// Data Abort
// 	beq data_abort_handler	// point of no return
// 	ret					// otherwise, return as okay

// Sync handler (svc from EL0 *or* data abort). Robust pattern for nested IRQ:
// - HW masks IRQ on exception entry (no mask_irq at start).
// - Save GPRs + ELR/SPSR/SP_EL0, then unmask; run C handler (IRQs allowed).
// - Mask, restore, eret. C must write syscall return to frame->x0 (not a reg);
//   restore loads it, so user sees it after eret.
sync_handler:
	save_trap_frame
	// bl fault_handler
	bl synchronous_handler
	load_trap_frame
	b context_switch_to_user

// Sync handler (data abort, kernel).
sync_handler_el1:
	mrs x0, esr_el1
	lsr x1, x0, #26
	bl data_abort_handler
	mov x0, #4
	b dummy_handler

// IRQ handler: save GPRs, call handler, restore, eret.
irq_handler:
	save_trap_frame
	bl interrupt_handler
	load_trap_frame
	b context_switch_to_user

// Dummy handler: panic with source exception entry number
dummy_handler:
	bl uart_debug_asm


// ======================== //
// === Exception Vector === //
// ======================== //

.section ".text.exceptions"
.align 11  // 2KB alignment (2^11 = 2048)

.global exception_vector_table
exception_vector_table:
	// Entry 0 - 3: Current Exception level with SP_EL0
	.align 7
	mov x0, #0
	b dummy_handler

	.align 7
	mov x0, #1
	b dummy_handler

	.align 7
	mov x0, #2
	b dummy_handler

	.align 7
	mov x0, #3
	b dummy_handler

	// Entry 4 - 7: Current Exception level with SP_ELx, x>0
	.align 7
	b sync_handler_el1	// REVIEW: route to detect nullptr dereference and other error exceptions

	.align 7
	mov x0, #5
	b dummy_handler

	.align 7
	mov x0, #6
	b dummy_handler

	.align 7
	mov x0, #7
	b dummy_handler

	// Entry 8 - 11: Lower Exception Level AArch64
	// Entry 8: Lower Exception Level AArch64, Synchronous Exceptions (*syscalls*)
	.align 7
	b sync_handler

	// Entry 9: Lower Exception Level AArch64, IRQ Exceptions (*interrupts*)
	.align 7
	b irq_handler

	.align 7
	mov x0, #10
	b dummy_handler
	
	.align 7
	mov x0, #11
	b dummy_handler

	// Entry 12 - 15: Lower Exception Level AArch32
	.align 7
	mov x0, #12
	b dummy_handler

	.align 7
	mov x0, #13
	b dummy_handler

	.align 7
	mov x0, #14
	b dummy_handler

	.align 7
	mov x0, #15
	b dummy_handler


// Exception initialization
.section ".text"
.global init_exceptions
init_exceptions:
	adr x0, exception_vector_table
	msr vbar_el1, x0
	dsb sy
	isb
	ret


// ========================= //
// === Context Switching === //
// ========================= //

.global context_switch
context_switch:
context_switch_to_kernel:
	// NOTE: KEEP THESE ABI SAVES! (OTHERWISE, USER DEBUGGING/GLOBAL STATE CORRUPTS)
	// (ABI) save general-purpose (callee-saved) registers on stack
	sub x9, sp, #96
	str x19, [x9, #0]
	stp x20, x21, [x9, #8]
	stp x22, x23, [x9, #24]
	stp x24, x25, [x9, #40]
	stp x26, x27, [x9, #56]
	stp x28, x29, [x9, #72]
	str x30, [x9, #88]
	mov sp, x9

	// switch EL0 -> EL1
	svc #0

	// (ABI) restore general-purpose (callee-saved) registers from stack
	mov x9, sp
	ldr x19, [x9, #0]
	ldp x20, x21, [x9, #8]
	ldp x22, x23, [x9, #24]
	ldp x24, x25, [x9, #40]
	ldp x26, x27, [x9, #56]
	ldp x28, x29, [x9, #72]
	ldr x30, [x9, #88]
	add sp, sp, #96
	ret

context_switch_to_user:
	// re-enable interrupts (I-bit in DAIF) when switching back to EL0
	// msr daifclr, #3
    eret

.global context_switch_initial
context_switch_initial:
	// complete behaviour as if after any of the C/C++ handlers
	load_trap_frame
	b context_switch_to_user

.global delay_asm
delay_asm:
	cbz x0, end_delay
	nop
	sub x0, x0, #1
	b delay_asm
end_delay:
	ret
