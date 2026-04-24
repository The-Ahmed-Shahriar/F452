#pragma once

#include "containers/runqueue.h"
#include "dispatch/interrupt.h"
#include "kernel.h"

// ================= //
// === Scheduler === //
// ================= //

class Scheduler {
  private:
	TaskDescriptor*		active_td;
    RunQueue			free_list;
    RunQueue			exit_queue;
    PrioRunQueue		ready_queue;
	InterruptQueues&	interrupt_queues;

  public:
	Scheduler(TaskManager& tm, InterruptQueues& iq);

    // Accessor methods
    TaskDescriptor* get_active_task() const;
    TaskDescriptor* get_next_active_task() const;
	size_t get_num_waiting() const;

	// Modifier methods: pop operations
    TaskDescriptor* fetch_next_free();
    TaskDescriptor* cycle_next_active();
	void cleanup_exited_tasks();
	int unblock_all_event_tasks(interrupt_t interrupt_id, int ret_value);
	
    // Modifier methods: push operations
    void schedule_exit(TaskDescriptor* td);
    void schedule_ready(TaskDescriptor* td);
	void schedule_event(TaskDescriptor* td, interrupt_t interrupt_id);
};

// Global scheduler instance
Scheduler& scheduler();

// Extern trap frame resources for exception handlers
extern "C" uintptr_t get_active_trapframe();
