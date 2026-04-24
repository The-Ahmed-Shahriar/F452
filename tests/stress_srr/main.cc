#include <lib452.h>
#include <string.h>
#include "uitime.h"


static const int GAP = 8000;
static const int NUM_PAIRS = static_cast<int>(message_t::COUNT) - 1;


// ============================ //
// === Communication Struct === //
// ============================ //

struct Communication {
	int a;
	int b;
	char c;
	Float d;
  public:
	Communication() : a(0), b(0), c(0), d(0) {}
	bool isZero() const {
		Float f0 = {0};
		return a == 0 && b == 0 && c == 0 && d == f0;
	}
};


// ==================== //
// === Client Tasks === //
// ==================== //

task(Receiver,
	int stid;
	int msgnum;
	message_t type;

	void main() {
		int counter = 0;
		int cycle = 0;
		Communication comm;

		for (;;) {
			Receive<Communication>(&stid, comm, type);
			Assert(comm.isZero(), "Receiver side data corruption!");
			Reply<Communication>(stid, comm, type);

			cycle += 1;
			if (cycle == GAP) {
				cycle = 0;
				counter += 1;
				Printf(
					"%sReceiver%s %d (tid = %d) handled %d messages\tmsgnum = %d | type = %d\r\n",
					C_L_YELLOW, C_RESET, msgnum, Tid(),
					counter*GAP, msgnum, static_cast<int>(type)
				);
			}
		}
	}
  public:
	Receiver() {
		// configure msgnum and message type
		Receive<int>(&stid, msgnum, message_t::DEFAULT);
		type = static_cast<message_t>(msgnum);
		Reply<int>(stid, msgnum, message_t::DEFAULT);
	}
);


task(Sender,
	int stid;
	int msgnum;
	message_t type;
	Receiver* receiver;

	void main() {
		int counter = 0;
		int cycle = 0;
		Communication comm = {};

		for (;;) {
			receiver->SendTo<Communication,Communication>(comm, comm, type);
			Assert(comm.isZero(), "Receiver side data corruption!");

			cycle += 1;
			if (cycle == GAP) {
				cycle = 0;
				counter += 1;
				Printf(
					"%sSender%s %d (tid = %d) handled %d messages\tmsgnum = %d | type = %d\r\n",
					C_L_CYAN, C_RESET, msgnum, Tid(),
					counter*GAP, msgnum, static_cast<int>(type)
				);
			}
		}
	}

  public:
	Sender() {
		// configure msgnum and message type
		Receive<int>(&stid, msgnum, message_t::DEFAULT);
		type = static_cast<message_t>(msgnum);
		Reply<int>(stid, msgnum, message_t::DEFAULT);
		
		// configure receiver
		Receive<Receiver*>(&stid, receiver, message_t::DEFAULT);
		Reply<int>(stid, msgnum, message_t::DEFAULT);
	}
);


// =================== //
// === Main Driver === //
// =================== //

void main() {
	// Initialize services - let the clock server run solo
	name_server();
	clock_server();
	io_server();

	
	// Initialize idle time and clock time UI task
	Create<UITiming,0>();
	Printf("UITiming %sinitialized%s\r\n", C_L_GREEN, C_RESET);

	// Initialize and readily start NUM_PAIRS sender/receiver task pairs that continuously send (no delaying)
	int num;
	for (int i = 1; i <= NUM_PAIRS; ++i) {
		// initialize the receiver
		Receiver* receiver = Create<Receiver,2>();
		receiver->SendTo<int,int>(i, num, message_t::DEFAULT);
		Assert(i == num, "message type mismatch");
		
		// initialize the sender
		Sender* sender = Create<Sender,2>();
		sender->SendTo<int,int>(i, num, message_t::DEFAULT);
		Assert(i == num, "message type mismatch");
		sender->SendTo<Receiver*,int>(receiver, num, message_t::DEFAULT);
	}

	Printf("Sender/Receiver pairs %sinitialized%s\r\n", C_L_BLUE, C_RESET);

	// On-demand reboot
	Getc();
	Reboot();
}
