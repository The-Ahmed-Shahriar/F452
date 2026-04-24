#include "system/devices/mcp2515.h"
#include "system/devices/timer.h"
#include "system/devices/uart.h"
#include "system/drivers/rpi.h"
#include "assert.h"
#include "config.h"
#include "handlers.h"
#include "interrupt.h"


// ===================================== //
// ===== Initialize Dispatch Table ===== //
// ===================================== //

using Handler_t = int(*)(interrupt_t);

InterruptDispatcher& interrupts() {
	static constexpr Handler_t dispatch_table[NUM_INTERRUPTS] = {
		{ interrupt_Timer },	// timer C1
		{ interrupt_Timer },	// timer C3
		{ interrupt_UART },		// uart rx
		{ interrupt_UART },		// uart tx
		{ interrupt_CAN },		// can
	};
	static InterruptDispatcher dispatcher(dispatch_table);
	return dispatcher;
}


// ============================ //
// ===== Interrupt Queues ===== //
// ============================ //

InterruptQueues& interrupt_queues() {
	static InterruptQueues iq;
	return iq;
}

InterruptQueues::InterruptQueues() {
	for (int i = 0; i < NUM_INTERRUPTS; ++i) {
		queues[i] = RunQueue(task_state_t::EVENT);
	}
}
RunQueue* InterruptQueues::operator[](interrupt_t interrupt_id) {
	if (interrupt_id == interrupt_t::COUNT) { return nullptr; }
	return &queues[static_cast<int>(interrupt_id)];
}


interrupt_t InterruptQueues::get_interrupt_id(uint16_t event_id, uint8_t event_arg1) {
	switch (event_id) {
		case event_t::TIMER_C1: return interrupt_t::TIMER_C1;
		case event_t::TIMER_C3: return interrupt_t::TIMER_C3;
		case event_t::UART:
			if (event_arg1 == io_t::RX) { return interrupt_t::UART_RX; }
			if (event_arg1 == io_t::TX) { return interrupt_t::UART_TX; }
			break;
		case event_t::CAN: return interrupt_t::CAN;
	}
	return interrupt_t::COUNT;
}
interrupt_t InterruptQueues::get_interrupt_id(event_t event_id, uint8_t event_arg1) {
	return get_interrupt_id(static_cast<uint16_t>(event_id), event_arg1);
}
interrupt_t InterruptQueues::fetch_interrupt_id(uint16_t event_id) {
	io_t mode;
	switch (event_id) {
		case event_t::TIMER_C1: return interrupt_t::TIMER_C1;
		case event_t::TIMER_C3: return interrupt_t::TIMER_C3;
		case event_t::UART:
			mode =  uart_get_io_mode();
			if (mode == io_t::RX) { return interrupt_t::UART_RX; }
			if (mode == io_t::TX) { return interrupt_t::UART_TX; }
			break;
		case event_t::CAN: return interrupt_t::CAN;
	}
	return interrupt_t::COUNT;
}


// ============================== //
// ===== Interrupt Handlers ===== //
// ============================== //

int interrupt_Timer(interrupt_t timer_id) {
	timer_increment_interrupt(timer_id);
	timer_clr_interrupt(timer_id);
	return Time_t().micros();
}

int interrupt_UART(interrupt_t interrupt_id) {
	uart_disable_interrupt(interrupt_id);
	uart_clr_interrupt(interrupt_id);
	return INTERRUPT_OK;
}

int interrupt_CAN(interrupt_t) {
	if (!gpio_get_event_detect_status(CAN_PIN)) { return INTERRUPT_NOT_OK; }
	mcp2515_update_receive_ready();		// needed to propagate canintf rx bits
	mcp2515_clr_interrupt(io_t::TX);
	mcp2515_clr_interrupt(io_t::RX);	// need to clear all canintf bits here!
	gpio_clr_event_detect_status(CAN_PIN);
	return INTERRUPT_OK;
}
