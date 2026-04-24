#pragma once

#include "core/kernel.h"
#include "config.h"

// Forward declarations
class PrioRunQueue;


// =============================== //
// === Simple Round Robin FIFO === //
// =============================== //

/** Round Robin FIFO data structure, using intrusive linked list of TD */
class RunQueue {
  private:
    TaskDescriptor *head, *tail;
    size_t sz;
    task_state_t auto_state;

  public:
    RunQueue(task_state_t auto_state = task_state_t::NONE);
    friend PrioRunQueue;

    // size operations
    bool empty() const;
    size_t size() const;

    // basic queue operations
    bool push_front(TaskDescriptor* td);
    TaskDescriptor* pop_back();
    TaskDescriptor* back() const;
};


// ================================== //
// === Priority-based Round Robin === //
// ================================== //

/** Priority-based Round Robin - multi-layered round robin */
class PrioRunQueue {
  private:
    RunQueue layers[NUM_TASK_PRIOS];

  public:
    PrioRunQueue(const task_state_t auto_state = task_state_t::NONE);

    // expose round robin size operations
    bool empty() const;
    size_t size() const;
    size_t size(task_prio_t prio) const;

    // expose round robin operations, prio controlled
    // treat all round robins as one after other by prio
    //   ==> "back" is the back of the most significant priority level's round robin
    bool push_front(TaskDescriptor* td);
    TaskDescriptor* pop_back();
    TaskDescriptor* back() const;
};
