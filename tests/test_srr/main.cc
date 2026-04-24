#include "debug.h"
#include "syscalls.h"

#define SENDER_DLOG(fmt, ...) DLOG(C_CYAN, " sender ", fmt __VA_OPT__(, __VA_ARGS__))
#define RECEIVER_DLOG(fmt, ...) DLOG(C_YELLOW, "receiver", fmt __VA_OPT__(, __VA_ARGS__))
#define PARENT_DLOG(fmt, ...) DLOG(C_PURPLE, " parent ", fmt __VA_OPT__(, __VA_ARGS__))


// ============================ //
// ===== K2 Config Params ===== //
// ============================ //

const int SEND_PRIO = 3;
const int RECV_PRIO = 1;

struct msg_t { char str[14] = "SENDER MSG :P"; int len() { return sizeof(*this); } };
struct rp_t { char str[16] = "RECEIVER MSG :D"; int len() { return sizeof(*this); } };


// ============================= //
// ===== K2 userspace test ===== //
// ============================= //

void k2_receiver() {
	// Prepare for receiving and repling to a message
	int stid = -1;
	msg_t msg;
	rp_t rp;

	// Test receive syscall
	RECEIVER_DLOG("waiting...");
	int msglen = Receive<msg_t>(&stid, msg, message_t::DEFAULT);
	Assert(msglen == msg.len(), "Mismatch: msglen == %d, msg.len() == %d", msglen, msg.len());
	RECEIVER_DLOG("received (len %d): %s", msglen, msg.str);
	
	// Test reply syscall
	RECEIVER_DLOG("replying (to %d): %s", stid, rp.str);
	int rplen = Reply<rp_t>(stid, rp, message_t::DEFAULT);
	Assert(rplen == rp.len(), "Mismatch: rplen == %d, rp.len() == %d", rplen, rp.len());
	RECEIVER_DLOG("replied (len %d): %s", rplen, rp.str);
	RECEIVER_DLOG("exiting...");
}

void k2_sender() {
	// Prepare for sending a message
	int rtid = Create(RECV_PRIO, k2_receiver);
	msg_t msg;
	rp_t rp;

	// Invoke syscalls
	SENDER_DLOG("sending: %s", msg.str);
	int rplen = Send<msg_t,rp_t>(rtid, msg, rp, message_t::DEFAULT);
	Assert(rplen == rp.len(), "Mismatch: rplen == %d, rp.len() == %d", rplen, rp.len());
	SENDER_DLOG("received (len %d): %s", rplen, rp.str);
	SENDER_DLOG("exiting...");
}

void k2_parent() {
	PARENT_DLOG("entering...");
	int stid = Create(SEND_PRIO, k2_sender);
	PARENT_DLOG("created sender: %d", stid);
	PARENT_DLOG("exiting...");
}


// ======================= //
// ===== Main Driver ===== //
// ======================= //

void main() {
	k2_parent();
}