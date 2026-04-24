#include <stdarg.h>
#include "core/dispatch/syscall.h"		// SyscallRequest defined in kernel
#include "core/task.h"
#include "base.h"


// Context switch subroutine (defined kernel)
extern "C" int context_switch(SyscallRequest* request);


// ========== //
// === K1 === //
// ========== //

int Create(int priority, void (*function)()) {
	SyscallRequest request = {
		syscall_t::CREATE,
		(uint64_t)priority,
		(uint64_t)function
	};
    return context_switch(&request);
}
int MyTid() {
	int tid;
	asm volatile("mrs %0, tpidrro_el0" : "=r"(tid));
	return tid;
}
int MyParentTid() {
	SyscallRequest request = {syscall_t::MY_PARENT_TID};
    return context_switch(&request);
}
void Yield() {
	SyscallRequest request = {syscall_t::YIELD};
    (void)context_switch(&request);
}
void Exit() {
	SyscallRequest request = {syscall_t::EXIT};
    (void)context_switch(&request);
}


// ========== //
// === K2 === //
// ========== //

int Send(int tid, const char *msg, int msglen, char *rp, int rplen) {
	// validate arguments first
	if (tid < 0 || tid >= NUM_TASKS) { return SYSCALL_SRR_NO_TASK; }
	if (tid == MyTid()) { return SYSCALL_SRR_TO_SELF; }
	if (msg == nullptr) { return SYSCALL_SRR_BAD_ARGS; }
	if (msglen <= 0) { return SYSCALL_SRR_BAD_ARGS; }
	if (rp == nullptr) { return SYSCALL_SRR_BAD_ARGS; }
	if (rplen <= 0) { return SYSCALL_SRR_BAD_ARGS; }
	// invoke syscall
	SyscallRequest request = {
		syscall_t::SEND,
		(uint64_t)tid,
		(uint64_t)msg,
		(uint64_t)msglen,
		(uint64_t)rp,
		(uint64_t)rplen
	};
	return context_switch(&request);
}
int Receive(int *tid, char *msg, int msglen) {
	// validate arguments first
	if (tid == nullptr) { return SYSCALL_SRR_BAD_ARGS; }
	if (msg == nullptr) { return SYSCALL_SRR_BAD_ARGS; }
	if (msglen <= 0) { return SYSCALL_SRR_BAD_ARGS; }
	// invoke syscall
	SyscallRequest request = {
		syscall_t::RECEIVE,
		(uint64_t)tid,
		(uint64_t)msg,
		(uint64_t)msglen
	};
	return context_switch(&request);
}
int Reply(int tid, const char *rp, int rplen) {
	// validate arguments first
	if (tid < 0 || tid >= NUM_TASKS) { return SYSCALL_SRR_NO_TASK; }
	if (tid == MyTid()) { return SYSCALL_SRR_TO_SELF; }
	if (rp == nullptr) { return SYSCALL_SRR_BAD_ARGS; }
	if (rplen <= 0) { return SYSCALL_SRR_BAD_ARGS; }
	// invoke syscall
	SyscallRequest request = {
		syscall_t::REPLY,
		(uint64_t)tid,
		(uint64_t)rp,
		(uint64_t)rplen
	};
	return context_switch(&request);
}


// ========== //
// === K3 === //
// ========== //

int AwaitEvent(int eventid, int arg1, int arg2) {
	// validate arguments first
	if (eventid < 0) { return SYSCALL_AWAIT_EVENT_INVAL; }
	// invoke syscall
	SyscallRequest request = {
		syscall_t::AWAIT_EVENT,
		(uint64_t)eventid,
		(uint64_t)arg1,
		(uint64_t)arg2
	};
	return context_switch(&request);
}


// ===================== //
// === K4 and beyond === //
// ===================== //

int IdleTime() {
	int idle;
	asm volatile("mrs %0, tpidr_el0" : "=r"(idle));
	return idle;
}
int Reboot() {
	SyscallRequest request = {syscall_t::REBOOT};
	return context_switch(&request);
}

__attribute__((noreturn)) int Panic(const char* file, int line, const char* func, const char* expr, const char* fmt, ...) {
	PanicTodo::Execute();
	va_list va;
	va_start(va, fmt);
	SyscallRequest request = {
		syscall_t::PANIC,
		reinterpret_cast<uint64_t>(file),
		(uint64_t)line,
		reinterpret_cast<uint64_t>(func),
		reinterpret_cast<uint64_t>(expr),
		reinterpret_cast<uint64_t>(fmt),
		reinterpret_cast<uint64_t>(&va)
	};
	context_switch(&request);
	va_end(va);
	return -1;		// shouldn't reach here
}

int NameTask(const char* name) {
	SyscallRequest request = {
		syscall_t::NAME_TASK,
		reinterpret_cast<uint64_t>(name)
	};
	return context_switch(&request);
}


// ===================== //
// === Panic utility === //
// ===================== //

panic_routine_t PanicTodo::checklist[CAP] = {};
int PanicTodo::count = 0;

void PanicTodo::Register(panic_routine_t routine) {
	if (count == CAP) { return; }
	checklist[count++] = routine;
}

void PanicTodo::Execute() {
	for (int i = 0; i < count; ++i) {
		checklist[i]();
	}
}
