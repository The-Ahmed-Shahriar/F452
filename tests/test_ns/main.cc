#include <lib452.h>

#define SERVER_DLOG(fmt, ...) DLOG(C_YELLOW, "server", fmt, __VA_ARGS__)
#define CLIENT_DLOG(fmt, ...) DLOG(C_CYAN, "client", fmt, __VA_ARGS__)
#define MAIN_DLOG(fmt, ...) DLOG(C_WHITE, " main ", fmt, __VA_ARGS__)


// ===================================== //
// ===== Name Server Config Params ===== //
// ===================================== //

const char SERVER_NAME[] = "cs452.uwaterloo.ca";
const int LEN = 20;


// ============================ //
// ===== Name Server Test ===== //
// ============================ //

void ns_server() {
	// Register server as
	SERVER_DLOG("registering ...");
	(void)RegisterAs(SERVER_NAME);

	// Prepare for receiving and replying to a message
	int stid = -1;
	char msg[LEN];
	int msglen = LEN;
	const char reply[] = "<<SERVER MSG>>";
	int rplen = 15;

	// Invoke syscalls
	SERVER_DLOG("waiting...");
	msglen = Receive(&stid, msg, msglen);
	SERVER_DLOG("received (len %d): %s", msglen, msg);
	SERVER_DLOG("replying (to %d): %s", stid, reply);
	rplen = Reply(stid, reply, rplen);
	SERVER_DLOG("exiting...");
}

void ns_client() {
	// Search for server
	CLIENT_DLOG("querying ...");
	int rtid = WhoIs(SERVER_NAME);

	// Prepare for sending a message
	const char msg[] = "<<CLIENT MSG>>";
	int msglen = 15;
	char reply[LEN];
	int rplen = LEN;

	// Invoke syscalls
	CLIENT_DLOG("sending (to %d): %s", rtid, msg);
	rplen = Send(rtid, msg, msglen, reply, rplen);
	CLIENT_DLOG("received (len %d): %s", rplen, reply);
	CLIENT_DLOG("exiting...");
}


// ======================= //
// ===== Main Driver ===== //
// ======================= //

void main() {
	(void)name_server();
	Create(1, ns_server);
	Create(1, ns_client);
}
