#include "core/message.h"
#include "system/devices/timer.h"
#include "debug.h"
#include "clockserver.h"
#include "services.h"
#include "syscalls.h"

// #define TEST_CS 1

#ifdef TEST_CS
#define CS_DLOG(fmt, ...) DLOG(C_PURPLE, "CS", fmt __VA_OPT__(, __VA_ARGS__))
#define NOTE_DLOG(cond, fmt, ...) if (cond) { DLOG(C_BLUE, "CS Stat", fmt __VA_OPT__(, __VA_ARGS__)); }
#else
#define CS_DLOG(fmt, ...) 
#define NOTE_DLOG(cond, fmt, ...)
#endif



// ====================================== //
// ===== Clock Server Notifier Task ===== //
// ====================================== //

task(ClockNotifier,
	// message feedback to clock server
	CSMessage msg;
	int parent, reply;

	// interrupt control timer fields
	const int DIV = 1000000 / C1_FREQUENCY;
	Time_t period;
	Time_t target;
	uint32_t& ticks;
	int32_t delta;

	// main real-time loop
	void main() {
		for (;;) {
			Send<CSMessage,int>(parent, msg, reply, message_t::CLOCK_SERVER);
			
			ticks += 1;
			target = target + period;
			AwaitEvent(event_t::TIMER_C1, target.micros());
			delta = Time_t().delta(target);

			// output every second
			NOTE_DLOG(
				(msg.ticks % DIV) == 0,
				"[%d] %uus, %d/%u",
				msg.ticks,
				Time_t().micros(),
				delta,
				C1_FREQUENCY
			);
		}
	}

  public:
	ClockNotifier() : msg(), reply(-1), period(C1_FREQUENCY), ticks(msg.ticks) {
		NameTask("ClockNotifier");
		parent = MyParentTid();
		target = Time_t();
		ticks = target.micros() / C1_FREQUENCY;
	}
); // ClockNotifier


// ============================= //
// ===== Clock Server Data ===== //
// ============================= //

CSMessage::CSMessage() : id(cscall_t::Tick), ticks(1u) {}
CSMessage::CSMessage(cscall_t id, uint32_t ticks) : id(id), ticks(ticks) {}

// Global Clock Server instance
ClockServer& clock_server() {
	static ClockServer* cs = Create<ClockServer, SERVER_PRIO>();
	return *cs;
}

// Clock server constructor, with support for singleton global state
ClockServer::ClockServer() : Super(CLOCK_SERVER_NAME), notifier_tid(-1), ticks(0), wait_bench() {
	// create notifier worker task
	NameTask("ClockServer");
	ClockNotifier* notifier = Create<ClockNotifier,SERVER_PRIO-1>();
	Assert((notifier != nullptr), "Failed to create clock server notifier!");
	notifier_tid = notifier->Tid();
}

// Priority queue order struct utilities
TimePrio::TimePrio(int stid, uint32_t ticks) : stid(stid), ticks(ticks) {}
bool TimePrio::operator<=(uint32_t ticks) const { return this->ticks <= ticks; }
bool TimePrio::operator<=(TimePrio& other) const { return ticks <= other.ticks; }


// ============================ //
// ===== Clock Server API ===== //
// ============================ //

void ClockServer::cscall_Tick() {
	Assert(stid == notifier_tid, "LHS: %s | RHS: %d", stid, notifier_tid);
	if (stid != notifier_tid) { return; }
	ret = ticks = msg.ticks;
	reply(stid);
}
void ClockServer::cscall_Time() {
	ret = ticks;
	reply(stid);
}
void ClockServer::cscall_Delay() {
	wait_bench.push({stid, ticks+msg.ticks});
}
void ClockServer::cscall_DelayUntil() {
	wait_bench.push({stid, msg.ticks});
}


// =================================== //
// ===== Clock Server Components ===== //
// =================================== //

void ClockServer::receive() {
	Receive<CSMessage>(&stid, msg, message_t::CLOCK_SERVER);
}
void ClockServer::process() {
	// Dispatch update
	switch (msg.id) {
		case cscall_t::Tick: 		cscall_Tick(); break;
		case cscall_t::Time: 		cscall_Time(); break;
		case cscall_t::Delay: 		cscall_Delay(); break;
		case cscall_t::DelayUntil:	cscall_DelayUntil(); break;
	}

	// wake up time-blocked tasks who's temporal conditions are satisfied
	while (!wait_bench.empty() && wait_bench.top() <= ticks) {
		TimePrio tp = wait_bench.pop();
		CS_DLOG("Unblocked TimePrio: (%d, %u)", tp.stid, tp.ticks);
		ret = ticks;
		reply(tp.stid);
	}
}
void ClockServer::reply(int rtid) {
	Reply<int>(rtid, ret, message_t::CLOCK_SERVER);
}


// ================================== //
// ===== Clock Server Interface ===== //
// ================================== //

// avoid srr for time query through direct communication shared member
// data race exists, but insignificant for our case (1 tick, or 10 ms)
int ClockServer::Time() const { return ticks; }

int ClockServer::Delay(int ticks) {
	int res;
	SendTo<CSMessage,int>(
		{cscall_t::Delay, (uint32_t)ticks},
		res, message_t::CLOCK_SERVER
	);
	return res;
}

int ClockServer::DelayUntil(int ticks) {
	if (ticks <= this->ticks) { return this->ticks; }
	int res;
	SendTo<CSMessage,int>(
		{cscall_t::DelayUntil, (uint32_t)ticks},
		res, message_t::CLOCK_SERVER
	);
	return res;
}
