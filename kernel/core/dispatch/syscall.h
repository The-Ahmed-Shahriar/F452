#pragma once

#include <stdint.h>
#include "config.h"
#include "def.h"
#include "handlers.h"


// ========================== //
// === Syscall Data Types === //
// ========================== //

/* Dispatcher communication */
struct SyscallRequest {
	syscall_t id;
	uint64_t args[NUM_SYSCALL_ARGS];
  public:
	SyscallRequest(syscall_t id=syscall_t::COUNT, uint64_t arg1=0, uint64_t arg2=0, uint64_t arg3=0, uint64_t arg4=0, uint64_t arg5=0, uint64_t arg6=0);
	SyscallRequest(SyscallRequest&)=default;
};

/* TD-TD direct communication */
struct KernelMessage {
	size_t rp_tid;	// the tid of task to reply to
	char* msg;
	int msglen;
	char* rp;
	int rplen;

  public:
  	KernelMessage(KernelMessage&)=default;
	KernelMessage();
	void reset();
};


// =================================== //
// ===== Syscall Implementations ===== //
// =================================== //

/* K1 */
int syscall_Create(SyscallRequest& request);
int syscall_MyTid(SyscallRequest& request);
int syscall_MyParentTid(SyscallRequest& request);
int syscall_Yield(SyscallRequest& request);
int syscall_Exit(SyscallRequest& request);

/* K2 */
int syscall_Send(SyscallRequest& request);
int syscall_Receive(SyscallRequest& request);
int syscall_Reply(SyscallRequest& request);

/* K3 */
int syscall_AwaitEvent(SyscallRequest& request);

/* K4 and onwards */
int syscall_IdleTime(SyscallRequest& request);
int syscall_Reboot(SyscallRequest& request);
int syscall_Panic(SyscallRequest& request);
int syscall_NameTask(SyscallRequest& request);