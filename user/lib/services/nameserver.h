#pragma once

#include "core/message.h"
#include "core/task.h"
#include "config.h"


// ======================== //
// === Name Server Data === //
// ======================== //

enum class nscall_t { RegisterAs, WhoIs };
typedef enum nscall_error_t {
	NSCALL_OK     = 0,
	NSCALL_NOT_OK = -1,
} nscall_error_t;

struct NSMessage {
	nscall_t id;
	char name[NS_NAME_SIZE];
  public:
	NSMessage();
	NSMessage(NSMessage&) = default;
	NSMessage(nscall_t id, const char* name);
};


// =================== //
// === Name Server === //
// =================== //

server(NameServer,
	// local data
	char names[NUM_TASKS][NS_NAME_SIZE];
	
	// msg passing fields
	int stid;				// sender tid
	NSMessage msg; int ret;	// message passing

  public:
	// Utility
	NameServer();

  private:
	// Implementation
	void nscall_RegisterAs();
	void nscall_WhoIs();

	// Server steps
	void receive();
	void process();
	void reply(int rtid);
); // NameServer
