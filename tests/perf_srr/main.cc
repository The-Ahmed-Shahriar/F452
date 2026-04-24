#include "system/devices/timer.h"
#include "config.h"
#include "debug.h"
#include "syscall.h"

#define PERF_LOG(fmt, ...) DLOG(C_CYAN, "perf", fmt __VA_OPT__(, __VA_ARGS__))


/**
 * Compiler flags:
 * - (x2) (PERF_OPT) compiler optimization
 * - (x4) (PERF_CACHE) data and instruction caches
 * - (x2) execution order => can control per compile/run
 * - (x3) message size => can control per compile/run
 */

const int SAMPLES = 50;
const int REPS = 50;

// control generation
static int msg_size;
static int send_prio;
static int recv_prio;
// result capture
static int result;


// ================================= //
// ===== Sender/Receiver Tasks ===== //
// ================================= //

void receiver() {
	// prepare for receiving and repling to a message
	int stid = -1;
	char msg[KERNEL_MSG_SIZE] = {0};
	int msglen = msg_size;
	const char reply[KERNEL_MSG_SIZE] = {0};
	int rplen = msg_size;

	// no measuring here - just loop
	for (int i = 0; i < SAMPLES; ++i)
	for (int j = 0; j < REPS; ++j) {
		volatile int res1 = Receive(&stid, msg, msglen);
		volatile int res2 = Reply(stid, reply, rplen);
		(void)res1; (void) res2;
	}
}

void sender() {
	// spawn receiver
	int rtid = Create(recv_prio, receiver);

	// prepare for sending a message
	const char msg[KERNEL_MSG_SIZE] = {0};
	int msglen = msg_size;
	char reply[KERNEL_MSG_SIZE] = {0};
	int rplen = msg_size;

	// run simulation
	Time_t start;
	for (int i = 0; i < SAMPLES; ++i)
	for (int j = 0; j < REPS; ++j) {
		volatile int res = Send(rtid, msg, msglen, reply, rplen);
		(void)res;
	}
	Time_t end;
	result = end.delta(start) / (SAMPLES*REPS);
}


// ======================= //
// ===== Main Driver ===== //
// ======================= //

void main() {
	const int sizes[] = {4, 64, 256};

	// prepare output strings for compiler settings
	#if defined(PERF_OPT)
	const char opt_str[] = "opt";
	#else
	const char opt_str[] = "noopt";
	#endif

	#if defined(PERF_NOCACHE)
	const char cache_str[] = "nocache";
	#elif defined(PERF_ICACHE)
	const char cache_str[] = "icache";
	#elif defined(PERF_DCACHE)
	const char cache_str[] = "dcache";
	#else
	const char cache_str[] = "bcache";
	#endif

	// iterate through each change
	for (int i = 0; i < 3; ++i)
	for (int sprio = 0; sprio < 2; ++sprio) {
		// configure test run
		msg_size = sizes[i];
		send_prio = sprio;
		recv_prio = 1-sprio;

		// run test
		Create(send_prio, sender);		// will finish sender/receiver - main has priority 2

		// output test as csv line
		char whofirst = (send_prio == 0) ? 'S' : 'R';
		PERF_LOG(
			"%s,%s,%c,%d,%d",
			opt_str,
			cache_str,
			whofirst,
			msg_size,
			result
		);
	}
}
