#pragma once


// =================== //
// === Task Config === //
// =================== //

constexpr const int STACK_BASE = (1 << 29);	// Starting address of userspace stack (512 MB)
constexpr const int STACK_SIZE = (1 << 22);	// Dictated size for each userspace stack (4 MB)
constexpr const int NUM_TASKS  = 128;			// The number of tasks
constexpr const int NUM_SYSCALL_ARGS = 6;		// Number of arguments allowed for a syscall
constexpr const int TASK_NAME_SIZE = 64;		// Maximum size of each task name


// ============================== //
// === Message Passing Config === //
// ============================== //

constexpr const int KERNEL_MSG_SIZE = 256;		// Maximum kernel message size (bytes)
constexpr const int NS_NAME_SIZE = 20;			// Maximum size of each name held by name server (bytes)


// ===================== //
// === Device Config === //
// ===================== //

constexpr const int C1_FREQUENCY = 10000; 	// Clock server tick size: 10,000 microseconds == 10 milliseconds
constexpr const int C3_FREQUENCY = 10000; 	// Clock server tick size: 10,000 microseconds == 10 milliseconds


// ==================== //
// === Public Types === //
// ==================== //

constexpr const int FLOAT_LOW = 16;
constexpr const int ASSERT_LINE = 75;

typedef enum event_t {
	/* K3 */ TIMER_C1=97, TIMER_C3=99,
	/* K4 */ UART=153, CAN=145,
} event_t;
constexpr const int NUM_EVENTS = 4;

typedef enum io_t { NONE=0, RX, TX, BOTH } io_t;

using WorkUnit = void(*)();

/** Preset return codes for set syscalls */
typedef enum error_t {
	// Generic
    SYSCALL_OK       = 0,
	SYSCALL_NOT_OK   = -6767,
    INTERRUPT_OK     = 0,
	INTERRUPT_NOT_OK = -6969,

    // Syscall: Create
    SYSCALL_CREATE_INVAL_PRIO  = -1,	// invalid priority 
    SYSCALL_CREATE_OUT_OF_TDS  = -2,	// kernel is out of task descriptors

	// Syscall: Send/Receive/Reply
	SYSCALL_SRR_NO_TASK       = -1,		// tid is not the task id of an existing task
	SYSCALL_SRR_TO_SELF       = -2,		// tid is the task id of the current task
	SYSCALL_SRR_INVALID       = -3,		// tid is the task id of a task in an invalid state
	SYSCALL_SRR_BAD_ARGS      = -4,		// invalid arguments
	
	// Syscall: AwaitEvent
	SYSCALL_AWAIT_EVENT_INVAL  = -1,	// invalid event

	// Syscall: (Clock Server)
	SYSCALL_CLOCK_SERVER_INVAL = -1,	// invalid clock server tid or cannot reach
	SYSCALL_CLOCK_SERVER_MINUS = -2,	// negative delay
} error_t;
