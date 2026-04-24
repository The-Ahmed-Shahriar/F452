#pragma once

/**
 * kernel.h
 * 
 * - Userspace initialization
 * - Task Descriptor (TD)
 * - Task Manager
 */

#include <stddef.h>
#include <stdint.h>
#include "containers/buffer.h"
#include "dispatch/syscall.h"
#include "system/devices/timer.h"
#include "config.h"
#include "def.h"

// Type declarations
typedef Buffer<size_t,NUM_TASKS-1> TidBuffer;


// ================================== //
// === Task Descriptor Trap Frame === //
// ================================== //

struct trapframe_t {
	static const int NUM_GPRS = 31;
	uintptr_t x[NUM_GPRS];
	uintptr_t sp_el0;
	uintptr_t elr_el1;
	uintptr_t spsr_el1;
	uintptr_t q0[2];		// floating point register q0 (128-bit)
};


// ============================ //
// === Special Task Runners === //
// ============================ //

// Initialize first task and idle task, then run first task
void kernel_run();


// ======================= //
// === Task Descriptor === //
// ======================= //

class TaskDescriptor {
  private:
    // unique identification initialization ticket
    static size_t ticket;
	// reference count children for exit queue logic
	size_t ref_count;

  public:
    // primary fields
    const size_t	tid;			// unique task identifier (tid)
    TaskDescriptor* parent;			// parent task descriptor
    task_prio_t     prio;			// task's priority
    task_state_t    state;			// task's current run state

	// context switching fields
    trapframe_t		trap; 			// trap frame with FULL register file
	uintptr_t& 		sp;				// stack pointer directly referencing into trap frame for convenience
	int64_t&       	ret; 			// task's return value (references trap frame's return register)

	// message passing fields
    TaskDescriptor* next;			// linked list next pointer for intrusive access
	TidBuffer 		sender_queue;	// list of tids of senders attempting to communicate with this TD
	SyscallRequest 	reqhold;		// hold a request - needed by blocked receiver
	KernelMessage 	msg;			// message being sent

	// miscellaneous fields
	char name[TASK_NAME_SIZE];		// task's name

  public:
    // initializers
    TaskDescriptor();
    void reset();
	void setup_task_frame(WorkUnit function);

	// stack pointer bounds
	uintptr_t sp_hi() const;
	uintptr_t sp_lo() const;

	// manipulate reference counters for TD recycling
	void incr_ref_count();
	void decr_ref_count();
	size_t get_ref_count() const;

	// debugging core dump
	void dump_debug_info();		// impl in debug.cc
}; // TaskDescriptor


// ===================================== //
// === Global Task Manager (Storage) === //
// ===================================== //

class TaskManager {
	TaskDescriptor tasks[NUM_TASKS];

	// idle timing members
	static const int CAP = 100;
	Buffer<int64_t,CAP> idle_intervals;
	Buffer<Time_t,CAP> idle_starts;
	Time_t idle_start;
	int64_t idle_sum;
	
  public:
  	TaskManager();
	TaskDescriptor* operator[](const size_t tid);

	// idle task api
	TaskDescriptor* idle_td;
	int64_t idle_percentage();
	void mark_idle_entry();
	void mark_idle_exit();
}; // TaskManager

// Global task manager
TaskManager& task_manager();
