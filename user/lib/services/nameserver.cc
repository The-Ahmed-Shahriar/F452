#include <string.h>
#include "core/message.h"
#include "debug.h"
#include "nameserver.h"
#include "syscalls.h"

// #define TEST_NS 1

#ifdef TEST_NS
#define NS_DLOG(fmt, ...) DLOG(C_PURPLE, "NS", fmt __VA_OPT__(, __VA_ARGS__))
#else
#define NS_DLOG(fmt, ...) 
#endif


// ============================ //
// ===== Name Server Data ===== //
// ============================ //

NSMessage::NSMessage() : id(nscall_t::RegisterAs), name("") {}
NSMessage::NSMessage(nscall_t id, const char* name) : id(id) {
	strncpy(this->name, name, NS_NAME_SIZE);
}

// Global Name Server instance
NameServer& name_server() {
	static NameServer* ns = Create<NameServer, SERVER_PRIO>();
	return *ns;
}

// Name server constructor, supporting global instance
NameServer::NameServer() : Super(nullptr) {
	NS_DLOG("Creating...");
	NameTask("NameServer");
}


// =========================== //
// ===== Name Server API ===== //
// =========================== //

void NameServer::nscall_RegisterAs() {
	NS_DLOG("\tnscall: RegisterAs");
	strncpy(names[stid], msg.name, NS_NAME_SIZE);
	NS_DLOG("\tAssigned task [%d] with name [%s]", stid, names[stid]);
	ret = NSCALL_OK;
}

void NameServer::nscall_WhoIs() {
	for (int i = 0; i < NUM_TASKS; ++i) {
		if (strncmp(names[i], msg.name, NS_NAME_SIZE) != 0) { continue; }
		NS_DLOG("\tQuerying (%s ==> %d) for task %d", names[i], i, stid);
		ret = i;
		return;
	}
	NS_DLOG("\tQuery not found for task %d", stid);
	ret = NSCALL_NOT_OK;
}


// ================================== //
// ===== Name Server Components ===== //
// ================================== //

void NameServer::receive() {
	NS_DLOG("Listening ...");
	int ret = Receive<NSMessage>(&stid, msg, message_t::NAME_SERVER); (void)ret;
	NS_DLOG("\tReceived %d bytes", ret);
}
void NameServer::process() {
	NS_DLOG("Processing ...");
	switch (msg.id) {
		case nscall_t::RegisterAs:	nscall_RegisterAs(); break;
		case nscall_t::WhoIs:		nscall_WhoIs(); break;
	}
	reply(stid);
}
void NameServer::reply(int rtid) {
	NS_DLOG("Replying ...");
	Reply<int>(rtid, ret, message_t::NAME_SERVER);
}
