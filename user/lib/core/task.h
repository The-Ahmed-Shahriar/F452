#pragma once

#include "core/assert.h"
#include "debug.h"
#include "message.h"


// Forward declare syscall stub
extern int MyTid();
extern int MyParentTid();
extern void Exit();

extern int RegisterAs(const char* name);
extern int WhoIs(const char* name);

	template<typename MESSAGE_T, typename REPLY_T>
extern int Send(int tid, MESSAGE_T message, REPLY_T& reply, message_t type);
	template<typename MESSAGE_T>
extern int Receive(int *tid, MESSAGE_T& message, message_t type);
	template<typename REPLY_T>
extern int Reply(int tid, REPLY_T reply, message_t type);


// ============ //
// === Core === //
// ============ //

using WorkUnit = void(*)();
template<typename DERIVED_T> class Task;

// starter stub - kernel context switch enters through this function!
extern "C" void task_start(WorkUnit task_function);

// driver to pass to Create syscall (invoked in child task stack space)
template<class TASK_T>
void task_driver() {
	TASK_T instance;
	instance.invoke();
	Exit();
}


// ============================================== //
// === Task Diretory (Userspace Task Manager) === //
// ============================================== //

class TaskDirectory {
	void* objects[NUM_TASKS];
  public:
	TaskDirectory();

	template<class TASK_T>
	TASK_T* get(int tid) {
		if (tid < 0 || tid >= NUM_TASKS) { return nullptr; }
		return static_cast<TASK_T*>(objects[tid]);
	}

	template<class TASK_T>
	void set(int tid, TASK_T* ptr) {
		if (tid < 0 || tid >= NUM_TASKS) { return; }
		objects[tid] = ptr;
	}
}; // TaskDirectory

TaskDirectory& task_directory();


// ======================= //
// === Task Base Class === //
// ======================= //

/**
 * Task Base Class
 * 
 * Inherit by using the `task` macro as:
 * 
 * 	task(<your-task-name>,
 * 		// use regularly as you would a C++ class
 * 	);
 * 
 * The only caveat is that you must define a private/protected main method 
 * override somewhere in your class definition.
 * 
 * 		private/protected:
 * 		void main();
 */
template<typename TASK_T>
class Task {
  protected:
	// store tid locally on user task stack
	const int tid;

	// interface witht the task driver for calling main
	void invoke() { static_cast<TASK_T*>(this)->main(); }
	template<typename T>
	friend void task_driver();

	// prevent arbitrary task construction - only implicit through inheritance
	Task() : tid(MyTid()) {
		// enforce a `main` method
		void (TASK_T::*check_has_main)() = &TASK_T::main;
		(void)check_has_main;
		// enlist self to task directory
		task_directory().set<TASK_T>(tid, static_cast<TASK_T*>(this));
	}

  public:
	int Tid() const { return tid; }

	// direct interfacing for the SRR syscalls
	template<typename MESSAGE_T, typename REPLY_T>
	int SendTo(MESSAGE_T message, REPLY_T& reply, message_t type) {
		return Send<MESSAGE_T,REPLY_T>(tid, message, reply, type);
	}
}; // Task


// ========================= //
// === Server Base Class === //
// ========================= //

/**
 * Server Base Class
 * 
 * `Server` itself inherits `Task`. Inherit by using the `server` macro as:
 * 
 * 	server(<your-server-name>,
 * 		// use regularly as you would a C++ class
 * 	);
 * 
 * The only caveat is that you must define a private/protected server methods 
 * override somewhere in your class definition for the following interface:
 * 
 * 		private/protected:
 * 		void receive();
 * 		void process();
 * 		void reply(int reply_tid);
 * 
 * It is strongly advisable that you define your own set of "system calls" for 
 * systematic handling of server requests. To do so, we recommend defining:
 * 
 * 	(i)   a enumeration of your request types
 * 	(ii)  a request/message struct using this enumeration
 * 	(iii) a set of private/protected helper methods for handling
 * 	(iv)  a set of public methods that wrap Send calls for other tasks (use 
 * 	      direct communication between tasks)
 * 	(v)   provide the server's registry name if needed through the `Super` constructor keyword
 */
template<typename SERVER_T>
class Server : public Task<Server<SERVER_T>> {
	friend Task<Server<SERVER_T>>;

  protected:
	Server(const char* name = nullptr) {
		// enforce required server methods
		void (SERVER_T::*check_has_receive)() = &SERVER_T::receive;
		void (SERVER_T::*check_has_process)() = &SERVER_T::process;
		void (SERVER_T::*check_has_reply)(int) = &SERVER_T::reply;

		// use to suppress compiler warnings
		(void)check_has_receive;
		(void)check_has_process;
		(void)check_has_reply;

		// register server to name server if possible
		if (name == nullptr) { return; }
		RegisterAs(name);
	}

  private:
	void main() {
		// server task pattern
		// have initialization be done by constructor (like in 343)
		SERVER_T* instance = static_cast<SERVER_T*>(this);
		for (;;) {
			instance->receive();
			instance->process();
			// delegate `reply(rtid)` to processing/handling;
		}
	}
}; // Server


// ========================== //
// === Courier Base Class === //
// ========================== //

/**
 * Courier Base Class
 * 
 * `Courier` itself inherits `Task`. Inherit by using the `courier` macro as:
 * 
 * 	courier(<your-courier-name>,
 * 		<request-type>, <message-type>, <reply-type>,
 * 		// use regularly as you would a C++ class
 * 	);
 * 
 * There are two caveats; one is that you must define a private/protected 
 * conversion method override somewhere in your class definition to allow the 
 * courier to reset its cycle.
 * 
 * 		private/protected:
 * 		void reply_to_request(<request-type>& request, const <reply-type>& reply);
 * 
 * Secondly, you must pass necessary arguments in your constructor to the super
 * courier type with the local keyword `Super` as follows:
 * 
 * 		public:
 * 		<your-courier-name>(...) : Super(
 * 			<sending-server-name>,			// registered to name server
 * 			<receiving-server-name>,		// registered to name server
 * 			<initial-request>,				// the first request object to send to sending-server
 * 			[<sending-server-checksum>],	// sending server message_t type matching
 * 			[<receiving-server-checksum>],	// receiving server message_t type matching
 * 		), ... { ... }
 */
template<typename COURIER_T, typename REQ_T, typename MSG_T, typename REPLY_T>
class Courier : public Task<Courier<COURIER_T,REQ_T,MSG_T,REPLY_T>> {
	friend Task<Courier<COURIER_T,REQ_T,MSG_T,REPLY_T>>;

  protected:
  	// server identifications
	int sender, receiver;
	message_t send_type, recv_type;

	// data holdings
	REQ_T request;
	MSG_T message;
	REPLY_T reply;

	Courier(const char* sender_name, const char* receiver_name, REQ_T init_req, message_t send_type=message_t::DEFAULT, message_t recv_type=message_t::DEFAULT)
		: send_type(send_type), recv_type(recv_type), request(init_req)
	{
		// enforce a method to convert reply back into a request
		void (COURIER_T::*check_has_reply_to_request)(REQ_T&, const REPLY_T&) = &COURIER_T::reply_to_request;
		(void)check_has_reply_to_request;

		// fetch server tids by name
		sender = WhoIs(sender_name);
		Assert(sender >= 0, "Invalid server");
		receiver = WhoIs(receiver_name);
		Assert(receiver >= 0, "Invalid server");
	}

  private:
	void main() {
		COURIER_T* instance = static_cast<COURIER_T*>(this);
		for (;;) {
			DLOG(C_YELLOW, "Courier", "[::main] loop");
			Send<REQ_T,MSG_T>(sender, request, message, send_type);
			DLOG(C_YELLOW, "Courier", "[::main] send1");
			Send<MSG_T,REPLY_T>(receiver, message, reply, recv_type);
			DLOG(C_YELLOW, "Courier", "[::main] send2");
			instance->reply_to_request(request, reply);
		}
	}
}; // Courier


// ====================== //
// === Utility Macros === //
// ====================== //

#define task(NAME, ...)									\
class NAME : public Task<NAME> {						\
    friend class Task<NAME>;							\
    __VA_ARGS__											\
};

#define server(NAME, ...)								\
class NAME : public Server<NAME> {						\
    friend class Server<NAME>;							\
	typedef Server<NAME> Super;							\
    __VA_ARGS__											\
};

#define courier(NAME, REQ_T, MSG_T, REPLY_T, ...) 		\
class NAME : public Courier<NAME,REQ_T,MSG_T,REPLY_T> {	\
	friend class Courier<NAME,REQ_T,MSG_T,REPLY_T>;		\
	typedef Courier<NAME,REQ_T,MSG_T,REPLY_T> Super;	\
	__VA_ARGS__											\
};
