#include <stdarg.h>
#include <stdint.h>
#include "system/drivers/rpi.h"
#include "system/util.h"
#include "def.h"
#include "uart.h"


// ===================== //
// ===== IO Params ===== //
// ===================== //

static char* const UART_BASE = (char*)(MMIO_BASE + 0x201000);
#define UART_REG(line, offset) (*(volatile uint32_t*)(UART_BASE + line * 0x200 + offset))

// UART register offsets
static const uint32_t UART_DR   = 0x00;
static const uint32_t UART_FR   = 0x18;
static const uint32_t UART_IBRD = 0x24;
static const uint32_t UART_FBRD = 0x28;
static const uint32_t UART_LCRH = 0x2c;
static const uint32_t UART_CR   = 0x30;

static const uint32_t UART_IFLS = 0x34;		// interrupt based UART registers
static const uint32_t UART_IMSC = 0x38;
static const uint32_t UART_RIS  = 0x3c;
static const uint32_t UART_MIS  = 0x40;
static const uint32_t UART_ICR  = 0x44;

// masks for specific fields in the UART registers
static const uint32_t UART_FR_BUSY = 0x08;
static const uint32_t UART_FR_RXFE = 0x10;
static const uint32_t UART_FR_TXFF = 0x20;
static const uint32_t UART_FR_RXFF = 0x40;
static const uint32_t UART_FR_TXFE = 0x80;

static const uint32_t UART_CR_UARTEN =   0x01;
static const uint32_t UART_CR_LBE    =   0x80;
static const uint32_t UART_CR_TXE    =  0x100;
static const uint32_t UART_CR_RXE    =  0x200;
static const uint32_t UART_CR_RTS    =  0x800;
static const uint32_t UART_CR_RTSEN  = 0x4000;
static const uint32_t UART_CR_CTSEN  = 0x8000;

static const uint32_t UART_LCRH_PEN       = 0x02;
static const uint32_t UART_LCRH_EPS       = 0x04;
static const uint32_t UART_LCRH_STP2      = 0x08;
static const uint32_t UART_LCRH_FEN       = 0x10;
static const uint32_t UART_LCRH_WLEN_LOW  = 0x20;
static const uint32_t UART_LCRH_WLEN_HIGH = 0x40;

static const uint32_t UART_MASK_OE   = (1 << 10);
static const uint32_t UART_MASK_BE   = (1 << 9);
static const uint32_t UART_MASK_PE   = (1 << 8);
static const uint32_t UART_MASK_FE   = (1 << 7);
static const uint32_t UART_MASK_RT   = (1 << 6);
static const uint32_t UART_MASK_TX   = (1 << 5);
static const uint32_t UART_MASK_RX   = (1 << 4);
static const uint32_t UART_MASK_DSRM = (1 << 3);
static const uint32_t UART_MASK_DCDM = (1 << 2);
static const uint32_t UART_MASK_CTSM = (1 << 1);
static const uint32_t UART_MASK_RIM  = (1 << 0);

static const uint32_t UART_MASK_RXRT = (UART_MASK_RT | UART_MASK_RX);


// =================== //
// ===== IO Init ===== //
// =================== //

// Configure the line properties (e.g, parity, baud rate) of a UART and ensure that it is enabled
void uart_config_and_enable(size_t line) {
	uint32_t baud_ival, baud_fval;
	uint32_t flag = UART_LCRH_FEN;

	switch (line) {
		// setting baudrate to approx. 115246.09844 (best we can do); 1 stop bit
		case SOUT:
			baud_ival = 26;
			baud_fval = 2;
			break;
		default: return;
	}

	// just clear screen and reset interrupts before configuring uart config
	uart_puts(line, "\033[2J\033[H\033[?25l\033[0m");
	while (UART_REG(line, UART_FR) & UART_FR_BUSY);
	UART_REG(line, UART_ICR) = 0x7FF;

	// line control registers should not be changed while the UART is enabled, so disable it
	uint32_t cr_state = UART_REG(line, UART_CR);
	UART_REG(line, UART_CR) = cr_state & ~UART_CR_UARTEN;

	// set the baud rate
	UART_REG(line, UART_IBRD) = baud_ival;
	UART_REG(line, UART_FBRD) = baud_fval;

	// set the line control registers: 8 bit, no parity, 1 or 2 stop bits, FIFOs enabled
	UART_REG(line, UART_LCRH) = UART_LCRH_WLEN_HIGH | UART_LCRH_WLEN_LOW | flag;

	// set rx/tx FIFO trigger levels (>= 1/8 full rx, <= 7/8 full tx respectively)
	if (line == SOUT) {
		UART_REG(line, UART_IFLS) = (0 << 3) | (1 << 0);
	}

	// re-enable the UART; enable both transmit and receive regardless of previous state
	UART_REG(line, UART_CR) = cr_state | UART_CR_UARTEN | UART_CR_TXE | UART_CR_RXE;
	UART_REG(line, UART_CR) &= ~(UART_CR_CTSEN | UART_CR_RTSEN);
}


// ======================= //
// ===== Blocking IO ===== //
// ======================= //

char uart_getc(size_t line) {
	while (UART_REG(line, UART_FR) & UART_FR_RXFE); // wait for data ready
	return UART_REG(line, UART_DR);
}

void uart_putc(size_t line, char c) {
	while (UART_REG(line, UART_FR) & UART_FR_TXFF); // wait for room in buffer
	UART_REG(line, UART_DR) = c;
}

void uart_putl(size_t line, const char* buf, size_t blen) {
	for (size_t i = 0; i < blen; i++) {
		uart_putc(line, *(buf+i));
	}
}

void uart_puts(size_t line, const char* buf) {
	while (*buf) {
		uart_putc(line, *buf);
		buf++;
	}
}

void uart_vprintf(size_t line, const char* fmt, va_list va) {
	char ch, buf[12];
	while ((ch = *(fmt++))) {
		if (ch != '%')
			uart_putc(line, ch);
		else {
			ch = *(fmt++);
			switch(ch) {
			case 'u':
				ui2a(va_arg(va, unsigned int), 10, buf);
				uart_puts(line, buf);
				break;
			case 'd':
				i2a(va_arg(va, int), buf);
				uart_puts(line, buf);
				break;
			case 'x':
				ui2a(va_arg(va, unsigned int), 16, buf);
				uart_puts(line, "0x");
				uart_puts(line, buf);
				break;
			case 'b':
				ui2a(va_arg(va, unsigned int), 2, buf);
				uart_puts(line, "0b");
				uart_puts(line, buf);
				break;
			case 'p':
				ui2a(va_arg(va, unsigned long), 16, buf);
				uart_puts(line, "0x");
				uart_puts(line, buf);
				break;
			case 's':
				uart_puts(line, va_arg(va, char*));
				break;
			case 'c':
				uart_putc(line, va_arg(va, int));
				break;
			case '%':
				uart_putc(line, ch);
				break;
			case '\0':
				return;
			}
		}
	}
}

void uart_printf(size_t line, const char *fmt, ...) {
	va_list va;
	va_start(va, fmt);
	uart_vprintf(line, fmt, va);
	va_end(va);
}


// =========================== //
// ===== Non-Blocking IO ===== //
// =========================== //

// computes data ready for reception condition
bool uart_rx_ready() {
	return !(UART_REG(SOUT, UART_FR) & UART_FR_RXFE);
}

// computes check for room in transmission buffer condition
bool uart_tx_ready() {
	return !(UART_REG(SOUT, UART_FR) & UART_FR_TXFF);
}

// consume char from rx line without busy readiness check
char uart_getc_async() {
	return UART_REG(SOUT, UART_DR);
}

// produce char to tx line without busy readiness check
void uart_putc_async(char c) {
	UART_REG(SOUT, UART_DR) = c;
}


// ======================== //
// ===== Interrupt IO ===== //
// ======================== //

io_t uart_get_io_mode() {
	if (UART_REG(SOUT, UART_MIS) & UART_MASK_RXRT) { return io_t::RX; }
	if (UART_REG(SOUT, UART_MIS) & UART_MASK_TX) { return io_t::TX; }
	return io_t::NONE;
}
void uart_clr_interrupt(interrupt_t interrupt_id) {
	if (interrupt_id == interrupt_t::UART_RX) { UART_REG(SOUT, UART_ICR) = UART_MASK_RXRT; }
	if (interrupt_id == interrupt_t::UART_TX) { UART_REG(SOUT, UART_ICR) = UART_MASK_TX; }
}

void uart_enable_interrupt(interrupt_t interrupt_id) {
	if (interrupt_id == interrupt_t::UART_RX) { UART_REG(SOUT, UART_IMSC) |= UART_MASK_RXRT; }
	if (interrupt_id == interrupt_t::UART_TX) { UART_REG(SOUT, UART_IMSC) |= UART_MASK_TX; }
}
void uart_disable_interrupt(interrupt_t interrupt_id) {
	if (interrupt_id == interrupt_t::UART_RX) { UART_REG(SOUT, UART_IMSC) &= ~UART_MASK_RXRT; }
	if (interrupt_id == interrupt_t::UART_TX) { UART_REG(SOUT, UART_IMSC) &= ~UART_MASK_TX; }
}


// ===================== //
// ===== Debugging ===== //
// ===================== //

extern "C" void uart_debug_asm(int entry_num) {
	uart_printf(SOUT, "[\033[31mYOU'RE COOKED\033[0m]\r\n  (by dummy_handler ==> \033[36m%d\033[0m)\r\n", entry_num);
	for (;;) {}
}
