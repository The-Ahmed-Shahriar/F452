#include "dispatch/syscall.h"
#include "assert.h"
#include "scheduler.h"


// ===================== //
// ===== Scheduler ===== //
// ===================== //

// Instantiate global scheduler instance
Scheduler& scheduler() {
	static Scheduler sched(task_manager(), interrupt_queues());
	return sched;
}

Scheduler::Scheduler(TaskManager& tm, InterruptQueues& iq)
		: active_td(nullptr), free_list(task_state_t::FREE), exit_queue(task_state_t::EXITED),
		  ready_queue(task_state_t::READY), interrupt_queues(iq) {
	for (int i = 0; i < NUM_TASKS; ++i) {
		free_list.push_front(tm[i]);
	}
}


// ============================ //
// ===== Accessor methods ===== //
// ============================ //

TaskDescriptor* Scheduler::get_active_task() const { return active_td; }
TaskDescriptor* Scheduler::get_next_active_task() const { return ready_queue.back(); }
size_t Scheduler::get_num_waiting() const { return ready_queue.size(); }


// ============================================ //
// ===== Modifier methods: pop operations ===== //
// ============================================ //

TaskDescriptor* Scheduler::fetch_next_free() {
	TaskDescriptor* td = free_list.pop_back();
	if (td != nullptr) { td->reset(); }
	return td;
}

TaskDescriptor* Scheduler::cycle_next_active() {
	// cycle logic to the next ready task
    active_td = ready_queue.pop_back();
	if (active_td == nullptr) { return active_td; }
    active_td->state = task_state_t::ACTIVE;
    return active_td;
}


void Scheduler::cleanup_exited_tasks() {
	size_t size = exit_queue.size();
	for (size_t i = 0; i < size; ++i) {
		TaskDescriptor* zombie = exit_queue.pop_back();
		if (zombie == nullptr) { continue; }
		if (zombie->get_ref_count() == 0) { (void)free_list.push_front(zombie); }
		else { (void)exit_queue.push_front(zombie); }
	}
}

int Scheduler::unblock_all_event_tasks(interrupt_t interrupt_id, int ret_value) {
	RunQueue* bench = interrupt_queues[interrupt_id];
	if (bench == nullptr) { return 0; }

	int count = bench->size();
	while (!bench->empty()) {
		TaskDescriptor* td = bench->pop_back();
		td->ret = ret_value;
		schedule_ready(td);
	}
	return count;
}


// ============================================= //
// ===== Modifier methods: push operations ===== //
// ============================================= //

void Scheduler::schedule_exit(TaskDescriptor* td) {
	// ignore nullptrs
	if (td == nullptr) { return; }
	// decrement reference count to parent, unless self-parented (idle task, main task)
	if (td->parent != nullptr && td->parent->tid != td->tid) { td->parent->decr_ref_count(); }
	// push to appropriate queue based on number of live child tasks alive
	if (td->get_ref_count() == 0) { (void)free_list.push_front(td); }
	else { (void)exit_queue.push_front(td); }
	// cooperate with scheduler to abdicate active task role
	if (td == active_td) { active_td = nullptr; }
}
void Scheduler::schedule_ready(TaskDescriptor* td) {
    if (td != nullptr) { (void)ready_queue.push_front(td); }
	if (td == active_td) { active_td = nullptr; }
}
void Scheduler::schedule_event(TaskDescriptor* td, interrupt_t interrupt_id) {
	if (td != nullptr) { (void)interrupt_queues[interrupt_id]->push_front(td); }
	if (td == active_td) { active_td = nullptr; }
}


// ======================================= //
// ===== Exception handler resources ===== //
// ======================================= //

uintptr_t get_active_trapframe() {
	TaskDescriptor* active_td = scheduler().get_active_task();
	_assert(active_td != nullptr, "no active task found when fetching trap frame");
	return reinterpret_cast<uintptr_t>(&active_td->trap);
}
