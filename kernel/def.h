#pragma once

// Enum size definition helper macro
#define _init_count(name, eclass) \
	constexpr int name = static_cast<int>(eclass::COUNT)


// ============================= //
// === Task Descriptor Types === //
// ============================= //

enum class task_state_t {
    NONE = -1,  // special, null state
    FREE = 0,
    ACTIVE, READY, EXITED,
    SEND, RECEIVE, REPLY,
    EVENT,
};

enum class task_prio_t {
    PRIO_0 = 0,			// Emergency tasks
    PRIO_1, PRIO_2,		// Server tasks
    PRIO_3, PRIO_4,		// Regular tasks
    PRIO_5,	PRIO_6,		// Lazy tasks
    PRIO_7,				// Idle task (ONLY)
	COUNT				// (Invalid)
};
_init_count(NUM_TASK_PRIOS, task_prio_t);


// ===================== //
// === Syscall Types === //
// ===================== //

enum class syscall_t {
	/* K1  */ CREATE=0, MY_TID, MY_PARENT_TID, YIELD, EXIT,
	/* K2  */ SEND, RECEIVE, REPLY,
	/* K3  */ AWAIT_EVENT,
	/* K4+ */ IDLE_TIME, REBOOT, PANIC, NAME_TASK,
	COUNT
};
_init_count(NUM_SYSCALLS, syscall_t);


// ======================= //
// === Interrupt Types === //
// ======================= //

enum class interrupt_t {
	/* K3 */ TIMER_C1=0, TIMER_C3,
	/* K4 */ UART_RX, UART_TX, CAN,
	COUNT
};
_init_count(NUM_INTERRUPTS, interrupt_t);
