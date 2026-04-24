#include "arch/trapframe.h"
#include "core/kernel.h"
#include "core/scheduler.h"
#include "system/devices/uart.h"
#include "system/drivers/gic.h"
#include "assert.h"
#include "def.h"
#include "handlers.h"


// =========================== //
// ===== Dispatch Tables ===== //
// =========================== //

template <size_t NUM_CALLS, typename ID_T, typename... PARAMS_T>
int DispatchTable<NUM_CALLS, ID_T, PARAMS_T...>::handle(ID_T id, PARAMS_T... args) const {
	// validate id ==> index identity mapping
	size_t idx = static_cast<int>(id);
	if (idx >= NUM_CALLS) { return -1738; }

	// directly access that handler
	return handlers[idx](args...);
}


// =========================== //
// ===== Handler Helpers ===== //
// =========================== //

TaskDescriptor* handler_entry() {
	// get currently active task, save stack pointer field
    TaskDescriptor* cur = scheduler().get_active_task();
	_assert(cur != nullptr, "no active task when entering exception handler!");
	return cur;
}

int handler_exit() {
	// schedule next task
    TaskDescriptor* next = scheduler().cycle_next_active();
	_assert(next != nullptr, "no more tasks to cycle (include idle task!)");

	// optimization: use thread pointer register to pass active tid
	asm volatile("msr tpidrro_el0, %0" :: "r"(next->tid));
	// optimization: user other thread pointer register to pass idle time percent
	asm volatile("msr tpidr_el0, %0" :: "r"(task_manager().idle_percentage()));
	asm volatile("isb");
	
	// finish if not idle task
	if (next != task_manager().idle_td) { return next->ret; }

	// try cleanup, then start idle task timing
	scheduler().cleanup_exited_tasks();
	task_manager().mark_idle_entry();
    return next->ret;
}


// =============================== //
// ===== Synchronous Handler ===== //
// =============================== //

int synchronous_handler(SyscallRequest* request) {
	_assert(request != nullptr, "synchronous handler: request is nullptr");
    TaskDescriptor* cur = handler_entry();

	// validate syscall ID
    if (static_cast<int>(request->id) >= NUM_SYSCALLS) {
        cur->ret = SYSCALL_NOT_OK;

	// dispatch system call otherwise
    } else {
		// dispatcher handles the destination of the current task
		cur->ret = syscalls().handle(request->id, *request);
	}

	// reschedule task if error code generated during syscall
	switch (request->id) {
		// negative values from tid fetchers aren't error values
		case syscall_t::MY_TID:
		case syscall_t::MY_PARENT_TID:
			break;
		default:
			if (cur->ret < 0) { scheduler().schedule_ready(cur); }
	}

	// follow handler exit protocol
	return handler_exit();
}


// ============================= //
// ===== Interrupt Handler ===== //
// ============================= //

int interrupt_handler() {
	// don't forget to reschedule the pre-empted task!
    TaskDescriptor* cur = handler_entry();

	// stop idle task timing if its the idle task that got interrupted
	if (cur == task_manager().idle_td) {
		task_manager().mark_idle_exit();
	}

	// fetch type of interrupt (with GICC_IAR)
	uint16_t event_id = gic_read_interrupt_id();
	interrupt_t interrupt_id = interrupt_queues().fetch_interrupt_id(event_id);

	// validate interrupt ID, then dispatch and unblock events if possible
	if (static_cast<int>(interrupt_id) < NUM_INTERRUPTS) {
		int ret = interrupts().handle(interrupt_id, interrupt_id);
		// uart_printf("interrupt %d\r\n", static_cast<int>(event_id));
		gic_write_interrupt_id(event_id);
		ret = scheduler().unblock_all_event_tasks(interrupt_id, ret);
	} else {
		gic_write_interrupt_id(event_id);
	}
	
	scheduler().schedule_ready(cur);
	return handler_exit();
}


// ============================== //
// ===== Data Abort Handler ===== //
// ============================== //

void data_abort_handler(uint64_t esr_el1, uint64_t ec) {
	// simple raise assertion error for now ...
	_assert(false, "%s%sDATA ABORT%s: ESR_EL1 = %x | EC = %x", C_BOLD, C_PURPLE, C_RESET, esr_el1, ec);
}
