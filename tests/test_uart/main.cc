#include <lib452.h>


// =================== //
// === Main Driver === //
// =================== //

static const char CLR_LINE[] = "\033[K";
static const int CLR_LINE_LEN = sizeof(CLR_LINE) - 1;

char getc() {
	if (!uart_rx_ready()) { AwaitEvent(event_t::UART, io_t::RX); }
	return uart_getc_async();
}

void putc(char ch) {
	if (!uart_tx_ready()) { AwaitEvent(event_t::UART, io_t::TX); }
	uart_putc_async(ch);
}

void main() {
	// Initialize services
	name_server();
	clock_server();

	for (;;) {
		char ch = getc();
		putc(ch);
		if (ch == 'q') { break; }
		if (ch == '\b') {
			for (int i = 0; i < CLR_LINE_LEN; ++i) { putc(CLR_LINE[i]); }
		}
		if (is_nl(ch)) { putc('\r'); putc('\n'); }
	}
	Delay(200);
	Reboot();
}
