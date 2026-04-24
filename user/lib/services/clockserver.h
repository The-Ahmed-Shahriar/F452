#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "containers/minheap.h"
#include "core/message.h"
#include "core/task.h"
#include "config.h"


// ========================= //
// === Clock Server Data === //
// ========================= //

enum class cscall_t { Tick=0, Time, Delay, DelayUntil };
typedef enum cscall_error_t {
	CSCALL_OK     = 0,
	CSCALL_NOT_OK = -1,
} cscall_error_t;

struct CSMessage {
	cscall_t id;
	uint32_t ticks;
  public:
	CSMessage();
	CSMessage(CSMessage&) = default;
	CSMessage(cscall_t id, uint32_t ticks);
};

// for tracking sender's tid by their interrupt time
struct TimePrio {
	int stid;
	uint32_t ticks;
  public:
	TimePrio(int stid=-1, uint32_t ticks=0);
	bool operator<=(uint32_t ticks) const;
	bool operator<=(TimePrio& other) const;
};


// ==================== //
// === Clock Server === //
// ==================== //

server(ClockServer,
	// local data
	int notifier_tid;
	uint32_t ticks;
	MinHeap<TimePrio,NUM_TASKS> wait_bench;
	
	// msg passing fields
	int stid;		// sender tid
	CSMessage msg;	// message passing
	int ret;

  private:
	// Implementation
	void cscall_Tick();
	void cscall_Time();
	void cscall_Delay();
	void cscall_DelayUntil();

	// Server steps
	void receive();
	void process();
	void reply(int rtid);

  public:
	// Utility
	ClockServer();
	int Time() const;
	int Delay(int ticks);
	int DelayUntil(int ticks);
); // ClockServer
