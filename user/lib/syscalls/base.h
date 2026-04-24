#pragma once

#include "core/message.h"
#include "core/task.h"


// =============================== //
// === Task Priority Constants === //
// =============================== //

constexpr const int SERVER_PRIO = 1;
constexpr const int UI_PRIO = 3;
constexpr const int APP_PRIO = 5;
constexpr const int DEFAULT_PRIO = 6;


// ========================== //
// === Base Syscall Stubs === //
// ========================== //

/* K1 */
int Create(int priority, void (*function)());
int MyTid();
int MyParentTid();
void Yield();
void Exit();

/* K2 */
int Send(int tid, const char *msg, int msglen, char *reply, int rplen);
int Receive(int *tid, char *msg, int msglen);
int Reply(int tid, const char *reply, int rplen);

/* K3 */
int AwaitEvent(int eventid, int arg1=-1, int arg2=-1);

/* K4 and onwards - utility */
int IdleTime();
int Reboot();
__attribute__((noreturn)) int Panic(const char* file, int line, const char* func, const char* expr, const char* fmt, ...);
int NameTask(const char* name);

/* Panic Utility */
using panic_routine_t = void (*)();
class PanicTodo {
	static const int CAP = 32;
	static panic_routine_t checklist[CAP];
	static int count;
  public:
	static void Register(panic_routine_t routine);
	static void Execute();
};


// ============================================ //
// === (K2) Message Passign Templated Stubs === //
// ============================================ //

template<typename MESSAGE_T, typename REPLY_T>
int Send(int tid, MESSAGE_T message, REPLY_T& reply, message_t type) {
	// prepare message buffer structs
	Message<MESSAGE_T> msg(type, message);
	const int rplen = Message<REPLY_T>::size();
	char rpbuf[rplen] = "";
	
	// send message and receive reply
	int ret = Send(
		tid,
		msg.marshall(),
		msg.size(),
		rpbuf,
		rplen
	);

	// write back reply request
	Assert(ret >= 0, "Send syscall returned %d", ret);
	Assert(ret == rplen, "Send-reply size mismatch: ret == %d, rplen == %d", ret, rplen);
	reply = Message<REPLY_T>::unmarshall(type, rpbuf, ENTITY_REPLIER);
	return sizeof(REPLY_T);
}

template<typename MESSAGE_T>
int Receive(int *tid, MESSAGE_T& message, message_t type) {
	// prepare message buffer structs
	const int msglen = Message<MESSAGE_T>::size();
	char msgbuf[msglen] = "";

	// receive message
	int ret = Receive(
		tid,
		msgbuf,
		msglen
	);

	// write back message request
	Assert(ret >= 0, "Receive syscall returned %d", ret);
	Assert(ret == msglen, "Receive size mismatch: ret == %d, msglen == %d", ret, msglen);
	message = Message<MESSAGE_T>::unmarshall(type, msgbuf, ENTITY_RECEIVER);
	return sizeof(MESSAGE_T);
}

template<typename REPLY_T>
int Reply(int tid, REPLY_T reply, message_t type) {
	// prepare message buffer structs
	Message<REPLY_T> rp(type, reply);

	// send reply
	int ret = Reply(
		tid,
		rp.marshall(),
		rp.size()
	);

	// write back reply request
	Assert(ret >= 0, "Reply syscall returned %d", ret);
	return sizeof(REPLY_T);
}


// ================================ //
// === (K1) User Task Templated === //
// ================================ //

template<typename TASK_T, int PRIO=DEFAULT_PRIO>
TASK_T* Create() {
	// spawn task and verify the spawn
	int tid = Create(PRIO, task_driver<TASK_T>);
	if (tid < 0 || tid >= NUM_TASKS) { return nullptr; }

	// fetch task object pointer from task directory
	return task_directory().get<TASK_T>(tid);
}
