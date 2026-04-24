#include <lib452.h>
#include <string.h>


// =================== //
// === Main Driver === //
// =================== //

const int PRIO = 4;

task(Client,
	void main() {
		// create new task
		// Delay(20);
		Client* next = Create<Client,PRIO>();
		uart_printf(SOUT, "Task %d rendezvous with task %d\r\n", Tid(), next->Tid());
	}
  public:
	Client() {}
);

void main() {
	// Initialize services - let the clock server run solo
	name_server();
	// clock_server();
	// io_server();

	// mimic client without consolidation
	Client* next = Create<Client,PRIO>();
	uart_printf(SOUT, "Task %d STARTED task %d\r\n", MyTid(), next->Tid());

	// builtin reboot
	// uart_getc(SOUT);
	// uart_printf(SOUT, "Rebooting...\r\n");
	// Reboot();
}
