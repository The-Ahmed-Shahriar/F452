#include <stdint.h>
#include <string.h>
#include "arch/trapframe.h"
#include "dispatch/syscall.h"
#include "system/devices/uart.h"
#include "assert.h"
#include "def.h"
#include "kernel.h"
#include "scheduler.h"


// ================================ //
// ===== Special Task Runners ===== //
// ================================ //

extern "C" void main();
extern "C" void task_start(WorkUnit task_function);
extern "C" void context_switch_initial(uintptr_t sp_el0);

// Idle user task
void idle_task() {
	for (;;) { asm volatile("wfi"); }
}

void kernel_run() {
	// initialize first task
    TaskDescriptor* first_td = scheduler().fetch_next_free();
    first_td->prio = task_prio_t::PRIO_2;
	first_td->parent = first_td;
	strncpy(first_td->name, "__main__", TASK_NAME_SIZE);
	first_td->setup_task_frame(main);
    scheduler().schedule_ready(first_td);
	asm volatile("msr tpidrro_el0, %0" :: "r"(first_td->tid));

	// initialize idle task
	TaskDescriptor*& idle_td = task_manager().idle_td;
	idle_td = scheduler().fetch_next_free();
	idle_td->prio = task_prio_t::PRIO_7;
	idle_td->parent = idle_td;
	strncpy(idle_td->name, "__idle__", TASK_NAME_SIZE);
	idle_td->setup_task_frame(idle_task);
    scheduler().schedule_ready(idle_td);
	asm volatile("msr tpidr_el0, %0" :: "r"(0));	// zero idle time

	// run the first task!
	(void)scheduler().cycle_next_active();
	context_switch_initial(first_td->sp);
}


// ===================================== //
// === Global Task Manager (Storage) === //
// ===================================== //

TaskManager::TaskManager() : tasks() {}
TaskDescriptor* TaskManager::operator[](const size_t tid) {
	if (tid >= NUM_TASKS) { return nullptr; }
	return tasks + tid;
}

// Global task manager (managing collection of TDs)
TaskManager& task_manager() {
	static TaskManager tm;
	return tm;
}

// Idle time percentage computation
int64_t TaskManager::idle_percentage() {
	// compute ratio parts
	if (idle_intervals.empty()) { return 0; }
	int64_t numerator = idle_sum;
	int64_t denominator = Time_t().delta(idle_starts.back());

	// compute ratio as raw float with shift
	return (numerator << FLOAT_LOW) / denominator;
}

void TaskManager::mark_idle_entry() {
	idle_start = Time_t();
}

void TaskManager::mark_idle_exit() {
	Time_t idle_end;

	// replace oldest idle time part
	if (idle_intervals.full()) {
		idle_sum -= idle_intervals.pop_back();
		idle_starts.pop_back();
	}

	// accumulate new idle time
	int64_t interval = idle_end.delta(idle_start);
	idle_intervals.push_front(interval);
	idle_starts.push_front(idle_start);
	idle_sum += interval;
}


// ========================== //
// ===== Task Desciptor ===== //
// ========================== //

size_t TaskDescriptor::ticket = 0;
TaskDescriptor::TaskDescriptor()
	: ref_count(0), tid(ticket++), trap(), sp(trap.sp_el0),
	  ret((int64_t&)trap.x[0]), sender_queue(), msg()
{
	_assert(sizeof(trap) == _TF_SIZE, "mismatching trap frame size at TD construction");
	reset();
}

void TaskDescriptor::reset() {
    parent = nullptr;
    prio   = task_prio_t::COUNT; 	// unreal task priority
    state  = task_state_t::NONE;	// unreal task state

    sp     = (tid+1) * STACK_SIZE + STACK_BASE;
	ret    = 0;
	
    next   = nullptr;
	sender_queue.reset();

	reqhold.id = syscall_t::COUNT;	// unreal syscall id
	msg.reset();

	name[0] = '\0';
}

void TaskDescriptor::setup_task_frame(WorkUnit function) {
	// set function as return value to to auto feed task_start
	ret = (uintptr_t)function;

	// overwrite execution state registers in fake stack push
	trap.elr_el1 = ((uintptr_t)task_start);
	trap.spsr_el1 = (0x00000000);
}

uintptr_t TaskDescriptor::sp_hi() const { return (tid+1) * STACK_SIZE + STACK_BASE; }
uintptr_t TaskDescriptor::sp_lo() const { return tid * STACK_SIZE + STACK_BASE; }

void TaskDescriptor::incr_ref_count() { ref_count += 1; }
void TaskDescriptor::decr_ref_count() { _assert(ref_count > 0, "negative TD ref count"); ref_count -= 1; }
size_t TaskDescriptor::get_ref_count() const { return ref_count; }
