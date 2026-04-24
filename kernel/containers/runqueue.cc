#include "runqueue.h"


// =================================== //
// ===== Simple Round Robin FIFO ===== //
// =================================== //

/**
 * Initialize with the automatic state to assign to pushed TD's state
 * If auto_state == TASK_STATE_NONE, don't touch state field
 */
RunQueue::RunQueue(task_state_t auto_state) : head(nullptr), tail(nullptr), sz(0), auto_state(auto_state) {}

bool RunQueue::empty() const { return (sz == 0); }
size_t RunQueue::size() const { return sz; }

// Return whether the task descriptor as actually enrolled into this FIFO
bool RunQueue::push_front(TaskDescriptor* td) {
	// validate input
    if (td == nullptr || td->next != nullptr) { return false; }
	// auto set state, if specified
    if (auto_state != task_state_t::NONE) { td->state = auto_state; }

	// reset head and appropriate next ptr
    if (tail == nullptr) { tail = head = td; }
    else { head = head->next = td; }
    sz += 1;
    return true;
}

// Automatically strip the popping TD's state, if an auto_state is set
TaskDescriptor* RunQueue::pop_back() {
    if (tail == nullptr) { return nullptr; }
    TaskDescriptor* td = tail;
    tail = tail->next;
    td->next = nullptr;  // disassociate TD from this FIFO

	// consolidate state (auto-revoke) and ptrs
    if (tail == nullptr) { head = nullptr; }
    if (auto_state != task_state_t::NONE) { td->state = task_state_t::NONE; }
	sz -= 1;
    return td;
}

TaskDescriptor* RunQueue::back() const { return head; }


// ====================================== //
// ===== Priority-based Round Robin ===== //
// ====================================== //

PrioRunQueue::PrioRunQueue(const task_state_t auto_state) {
    // fix auto_state fields of each layers if specified
    if (auto_state == task_state_t::NONE) { return; }
    for (int prio = 0; prio < NUM_TASK_PRIOS; ++prio) {
        layers[prio].auto_state = auto_state;
    }
}

bool PrioRunQueue::empty() const {
    for (int prio = 0; prio < NUM_TASK_PRIOS; ++prio) {
        if (!layers[prio].empty()) { return false; }
    }
    return true;
}

size_t PrioRunQueue::size() const {
    size_t sz = 0;
    for (int prio = 0; prio < NUM_TASK_PRIOS; ++prio) {
        sz += layers[prio].size();
    }
    return sz;
}

size_t PrioRunQueue::size(task_prio_t prio) const {
    return layers[static_cast<size_t>(prio)].size();
}

bool PrioRunQueue::push_front(TaskDescriptor* td) {
    if (td == nullptr) { return false; }
    return layers[static_cast<size_t>(td->prio)].push_front(td);
}

TaskDescriptor* PrioRunQueue::pop_back() {
    TaskDescriptor* td;
    for (int prio = 0; prio < NUM_TASK_PRIOS; ++prio) {
        td = layers[prio].pop_back();
        if (td != nullptr) { break; }
    }
    return td;
}

TaskDescriptor* PrioRunQueue::back() const {
    TaskDescriptor* td;
    for (int prio = 0; prio < NUM_TASK_PRIOS; ++prio) {
        td = layers[prio].back();
        if (td != nullptr) { break; }
    }
    return td;
}
