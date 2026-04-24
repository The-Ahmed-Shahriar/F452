#include <string.h>
#include "core/kernel.h"
#include "core/scheduler.h"
#include "system/devices/mcp2515.h"
#include "system/devices/uart.h"
#include "assert.h"
#include "config.h"
#include "syscall.h"


// ================================= //
// ===== Syscall Argument Type ===== //
// ================================= //

SyscallRequest::SyscallRequest(syscall_t id, uint64_t arg1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5, uint64_t arg6)
	: id{id}, args{arg1, arg2, arg3, arg4, arg5, arg6} {}

KernelMessage::KernelMessage() { reset(); }
void KernelMessage::reset() {
	rp_tid = NUM_TASKS;
	msg = rp = nullptr;
	msglen = rplen = 0;
}


// ===================================== //
// ===== Initialize Dispatch Table ===== //
// ===================================== //

using Handler_t = int(*)(SyscallRequest&);

SyscallDispatcher& syscalls() {
	static constexpr Handler_t syscall_table[NUM_SYSCALLS] = {
		{ syscall_Create },
		{ syscall_MyTid },
		{ syscall_MyParentTid },
		{ syscall_Yield },
		{ syscall_Exit },
		{ syscall_Send },
		{ syscall_Receive },
		{ syscall_Reply },
		{ syscall_AwaitEvent },
		{ syscall_IdleTime },
		{ syscall_Reboot },
		{ syscall_Panic },
		{ syscall_NameTask }
	};
	static SyscallDispatcher dispatcher(syscall_table);
	return dispatcher;
}


// =================================== //
// ===== Syscall Implementations ===== //
// =================================== //

/* Common prologue/epilogue sections in the syscalls */

// can assume current valid TD* is `active_task`
#define syscall_get_active() \
	TaskDescriptor* active_task = scheduler().get_active_task(); \
	if (active_task == nullptr) { return SYSCALL_NOT_OK; }


// =================================== //
// ===== K1: Elementary syscalls ===== //
// =================================== //

/**
 * `syscall_Create`
 * 
 * Allocates and initializes a task descriptor, using the given priority, and 
 * the given function pointer as a pointer to the entry point of executable 
 * code, essentially a function with no arguments and no return value. When 
 * `Create` returns, the task descriptor has all the state needed to run the 
 * task, the task's stack has been suitably initialized, and the task has been 
 * entered into its ready queue so that it will run the next time it is 
 * scheduled.
 */
int syscall_Create(SyscallRequest& request) {
	// handle syscall inputs
    int priority = request.args[0];
    WorkUnit function = (WorkUnit)request.args[1];
    if (priority < 0 || priority >= NUM_TASK_PRIOS) { return SYSCALL_CREATE_INVAL_PRIO; }
    if (function == nullptr) { return SYSCALL_NOT_OK; }

    // allocate new task descriptor
    TaskDescriptor* parent = scheduler().get_active_task();
    TaskDescriptor* child = scheduler().fetch_next_free();
    if (child == nullptr) { return SYSCALL_CREATE_OUT_OF_TDS; }

    // initialize new task
	child->reset();
    child->parent = parent;
    child->prio = static_cast<task_prio_t>(priority);
	parent->incr_ref_count();

	// setup new task's fake trap frame containing the system registers and return value x0 with task's main function
	child->setup_task_frame(function);

    // conclude by scheduling all tasks neccesary (parent just ran, so by fairness, child first (if equal priority))
    scheduler().schedule_ready(child);
	scheduler().schedule_ready(parent);
    return child->tid;
}

/**
 * `syscall_MyTid`
 * 
 * Returns the task id of the calling task.
 */
int syscall_MyTid(SyscallRequest&) {
    syscall_get_active();
	scheduler().schedule_ready(active_task);
    return active_task->tid;
}

/**
 * `syscall_MyParentTid`
 * 
 * Returns the task id of the task that created the calling task. This will be 
 * problematic only if the parent task has exited or been destroyed, in which 
 * case the return value is implementation-dependent.
 * 
 * Implementation defined behaviour: return a negative value indicating that 
 * the parent has exited. Since task ID's start at 0, the returned value will 
 * be -1*(1+parent_tid), which can be reverted to find the task ID of the 
 * original parent task, if needed. This is more so for debugging the kernel.
 */
int syscall_MyParentTid(SyscallRequest&) {
    syscall_get_active();
    if (active_task->parent == nullptr) { return SYSCALL_NOT_OK; }

	// return negative TID if parent exited already
	// since tid starts at 0, this case should return -(1+parent_tid)
	int ret = active_task->parent->tid;
	if (active_task->parent->state == task_state_t::EXITED) { ret = -1-ret; }
	
	scheduler().schedule_ready(active_task);
    return ret;
}

/**
 * `syscall_Yield`
 * 
 * Causes a task to pause executing. The task is moved to the end of its 
 * priority queue, and will resume executing when next scheduled.
 */
int syscall_Yield(SyscallRequest&) {
    syscall_get_active();
    scheduler().schedule_ready(active_task);
    return SYSCALL_OK;
}

/**
 * `syscall_Exit`
 * 
 * Causes a task to cease execution permanently. It is removed from all 
 * priority queues, send queues, receive queues and event queues. Resources 
 * owned by the task, primarily its memory and task descriptor, **will** be 
 * reclaimed.
 */
int syscall_Exit(SyscallRequest&) {
    syscall_get_active();
	scheduler().schedule_exit(active_task);		// schedule for exit protocol (TD recycle bin)
	scheduler().cleanup_exited_tasks();			// clean up any zombies in the recycle bin
    return SYSCALL_OK;
}


// ======================================== //
// ===== K2: Message-passing syscalls ===== //
// ======================================== //

/**
 * `do_receive`
 * 
 * True implemenation for performing the receive syscall; needed since receive 
 * may block, requiring delagation of the actual receive to the next potential 
 * sender, who will unblock and complete the receive call.
 * 
 * CRITICAL PREREQUISITES
 *   - `receiver` is a valid TD (not `nullptr`)
 *   - `receiver` is an actual receiver (either receive-block or from syscall)
 *   - `receiver->sender_queue` is non-empty
 */
int do_receive(TaskDescriptor* receiver) {
	// validate receiver
	_assert(receiver != nullptr, "receiver is nullptr");
	_assert(receiver->state == task_state_t::RECEIVE, "do_receive: receiver state %d", static_cast<int>(receiver->state));
	_assert(!receiver->sender_queue.empty(), "receiver has no senders");
	
	// fetch next sender tid
	size_t stid = receiver->sender_queue.pop_back();
	_assert(stid < NUM_TASKS, "invalid sender task id %d", stid);
	_assert(stid != receiver->tid, "receiver %d is trying to receive from itself", receiver->tid);

	// fetch next sender TD
	TaskDescriptor* sender = task_manager()[stid];
	_assert(sender != nullptr, "sender task %d is nullptr", stid);

	// update sender state to reply-blocked
	_assert(sender->state == task_state_t::SEND, "sender task %d is not send-blocked during task %d's receive", stid, receiver->tid);
	sender->state = task_state_t::REPLY;

	// fetch message transfer parameters
	KernelMessage& msg = sender->msg;
	SyscallRequest& request = receiver->reqhold;

	// extract parameters from receiver's original syscall request
	int* req_tid = (int*)request.args[0];
	char* req_msg = (char*)request.args[1];
	int req_msglen = request.args[2];
	_assert(req_msglen == msg.msglen, "req_msglen == %d  |  msg.msglen == %d\r\n\t    req_msg = %s", req_msglen, msg.msglen, req_msg);
	_assert(msg.msg != nullptr, "provided message is empty");

	// copy msg info to output ptrs in request
	*req_tid = stid;
	(void)memcpy(req_msg, msg.msg, req_msglen);
	asm volatile("dsb sy" ::: "memory");
	asm volatile("isb");

	// copy return value for receiver as well (blocking case)
	receiver->ret = req_msglen;
	scheduler().schedule_ready(receiver);
	return req_msglen;
}

/**
 * `syscall_Send`
 * 
 * Sends a message to another task and receives a reply. The message, in a 
 * buffer in the sending task's memory, is copied to the memory of the task to 
 * which it is sent by the kernel. `Send()` supplies a buffer into which the 
 * reply is to be copied, and the size of the reply buffer, so that the kernel 
 * can detect overflow. When `Send()` returns without error it is guaranteed 
 * that the message has been received, and that a reply has been sent, not 
 * necessarily by the same task. The kernel will not overflow the reply buffer.
 * If the size of the reply set exceeds rplen, the reply is truncated and the 
 * buffer contains the first rplen characters of the reply. The caller is 
 * expected to check the return value and to act accordingly. There is no 
 * guarantee that `Send()` will return. If, for example, the task to which the 
 * message is directed never calls `Receive()`, `Send()` never returns and the 
 * sending task remains blocked forever. `Send()` has a passing resemblance, 
 * and no more, to a remote procedure call.
 */
int syscall_Send(SyscallRequest& request) {
	syscall_get_active();

	// validate receiver tid
	size_t rtid = request.args[0];
	if (rtid == active_task->tid) { return SYSCALL_SRR_TO_SELF; }
	if (rtid >= NUM_TASKS) { return SYSCALL_SRR_NO_TASK; }

	// validate receiver task descriptor
	TaskDescriptor* receiver = task_manager()[rtid];
	if (receiver == nullptr) { return SYSCALL_SRR_NO_TASK; }

	// validate receiver scheduling state
	switch (receiver->state) {
		case task_state_t::NONE:
		case task_state_t::FREE:
		case task_state_t::EXITED:
			return SYSCALL_SRR_NO_TASK;
		default: break;
	}

	// prepare a clean message slate on sender side kernel message buffer
	KernelMessage& msg = active_task->msg;
	msg.reset();

	// populate sender msg struct
	msg.rp_tid = active_task->tid;
	msg.msg    = (char*)request.args[1];
	msg.msglen = request.args[2];
	msg.rp     = (char*)request.args[3];
	msg.rplen  = request.args[4];

	// push msg onto receiver's msg buffer (logically)
	receiver->sender_queue.push_front(active_task->tid);
	active_task->state = task_state_t::SEND;

	// unblock receiver if they are ready to receive, and cooperate by finishing their syscall
	if (receiver->state == task_state_t::RECEIVE) {
		int ret = do_receive(receiver);
		if (ret < 0) { return ret; }
	}
	return msg.rplen;
}

/**
 * `syscall_Receive`
 * 
 * If there are no unreceived Sends for this caller, `Receive()` blocks until a
 * message is Sent to the caller. Receive returns with the sent message in its 
 * message buffer and tid set to the task id of the task that sent the message.
 * The argument msg must point to a buffer at least as large as `msglen`. The 
 * kernel will not overflow the message buffer. If the size of the incoming 
 * message set exceeds `msglen`, the message is truncated and the buffer 
 * contains the first msglen characters of the message sent. The caller is 
 * expected to check the return value and to act accordingly.
 */
int syscall_Receive(SyscallRequest& request) {
	syscall_get_active();

	// set request parameters internally for recevier TD
	active_task->reqhold = request;
	active_task->state = task_state_t::RECEIVE;

	// block if no senders to choose from
	if (active_task->sender_queue.empty()) {
		return SYSCALL_OK;
	}

	// otherwise, perform msg receiption normally
	return do_receive(active_task);
}

/**
 * `syscall_Reply`
 * 
 * Sends a reply to a task that previously sent a message. When it returns 
 * without error, the reply has been copied into the sender's memory. The 
 * calling task and the sender return at the same logical time, so whichever 
 * is of higher priority runs first.
 */
int syscall_Reply(SyscallRequest& request) {
	syscall_get_active();

	// validate sender (the TD being replied to)
	size_t stid = request.args[0];
	if (stid == active_task->tid) { return SYSCALL_SRR_TO_SELF; }
	if (stid >= NUM_TASKS) { return SYSCALL_SRR_NO_TASK; }

	// validate sender task descriptor
	TaskDescriptor* sender = task_manager()[stid];
	if (sender == nullptr) { return SYSCALL_SRR_NO_TASK; }

	// validate sender scheduling state
	if (sender->state != task_state_t::REPLY) { return SYSCALL_SRR_INVALID; }

	// prepare reply transfer parameters
	KernelMessage& msg = sender->msg;
	const char* req_reply = (char*)request.args[1];
	int req_rplen = request.args[2];
	_assert(req_rplen == msg.rplen, "req_rplen == %d  |  msg.rplen == %d", req_rplen, msg.rplen);

	// copy reply string and length to sender's reply buffer
	(void)memcpy(msg.rp, req_reply, req_rplen);
	asm volatile("dsb sy" ::: "memory");
	asm volatile("isb");

	// disassociate user space strings after updating return values
	sender->ret = req_rplen;
	msg.reset();

	// reschedule both self and sender back to ready queue (replier just ran - by fairness, let sender activate first if equal priority)
	scheduler().schedule_ready(sender);
	scheduler().schedule_ready(active_task);
	return req_rplen;
}


// ======================================== //
// ===== K3: Interrupt await syscalls ===== //
// ======================================== //

/**
 * `syscall_AwaitEvent` 
 * 
 * Blocks until the event identified by eventid occurs then returns with event-
 * specific data, if any.
 */
int syscall_AwaitEvent(SyscallRequest& request) {
	syscall_get_active();

	// Figure out if the event is valid
	uint16_t event_id = request.args[0];
	uint32_t event_arg1 = request.args[1];
	interrupt_t interrupt_id = interrupt_queues().get_interrupt_id(event_id, event_arg1);

	// Route the current task descriptor to the appropriate wait queue for correct event
	if (interrupt_id == interrupt_t::COUNT) { return SYSCALL_AWAIT_EVENT_INVAL; }
	scheduler().schedule_event(active_task, interrupt_id);

	// Cooperate by enabling interrupt flags as needed
	switch (interrupt_id) {
		case interrupt_t::TIMER_C1:
		case interrupt_t::TIMER_C3:
			timer_set_interrupt(interrupt_id, Time_t(event_arg1));
			break;
		case interrupt_t::UART_TX:
		case interrupt_t::UART_RX:
			uart_enable_interrupt(interrupt_id);
			break;
		case interrupt_t::CAN:
			// do nothing - let gpio pin handle automatically
			break;
		default: break;
	}
	return SYSCALL_OK;
}


// =================================== //
// ===== K4 and beyond - Utility ===== //
// =================================== //

int syscall_IdleTime(SyscallRequest&) {
	return task_manager().idle_percentage();
}

extern "C" void _reboot();
int syscall_Reboot(SyscallRequest&) {
	uart_printf(SOUT, "\033[H\033[r\033[H\033c\033[H\033[2J");
	_reboot();
	_assert(false, "REBOOT DIDN'T WORK");
	return 0;
}

extern void _vpanic(
	const char* file,
	int line,
	const char* func,
	const char* expr,
	const char* fmt,
	va_list* va
);
int syscall_Panic(SyscallRequest& request) {
	// fetch args
	const char* file = reinterpret_cast<const char*>(request.args[0]);
	int line = request.args[1];
	const char* func = reinterpret_cast<const char*>(request.args[2]);
	const char* expr = reinterpret_cast<const char*>(request.args[3]);
	const char* fmt  = reinterpret_cast<const char*>(request.args[4]);
	va_list* va      = reinterpret_cast<va_list*>(request.args[5]);
	
	// print assertion message
	_vpanic(file, line, func, expr, fmt, va);
	return 0;
}

int syscall_NameTask(SyscallRequest& request) {
	syscall_get_active();
	const char* name = reinterpret_cast<const char*>(request.args[0]);
	strncpy(active_task->name, name, TASK_NAME_SIZE-1);
	active_task->name[TASK_NAME_SIZE-1] = '\0';
	scheduler().schedule_ready(active_task);
	return SYSCALL_OK;
}
