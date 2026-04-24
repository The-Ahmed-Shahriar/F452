#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "config.h"

enum class interrupt_t;

constexpr const int CAN_HEAD_BYTES = 5;
constexpr const int CAN_DATA_BYTES = 8;


// marklin-CAN data frame
typedef struct MarklinFrame {
	uint8_t prio;					// 2+2 bit
	uint8_t cmd;					// 8 bit
	bool res;						// 1 bit
	uint16_t hash;					// 16 bit
	uint8_t dlc;					// 4 bit, value 0-8
	uint8_t data[CAN_DATA_BYTES];	// 8*N bits, where N == [dlc]
} MarklinFrame;

// MCP config routines
void mcp2515_init(void);
int mcp2515_fakerecv();

// MCP IO check status routines
bool mcp2515_transmit_ready();
bool mcp2515_receive_ready_direct();

bool mcp2515_receive_ready();
void mcp2515_update_receive_ready();
void mcp2515_clr_interrupt(io_t mode);

// primitive Marklin IO routines
void mcp2515_transmit_frame(MarklinFrame& frame);
MarklinFrame mcp2515_receive_frame(void);
