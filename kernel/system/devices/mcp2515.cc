#include "system/drivers/spi.h"
#include "assert.h"
#include "def.h"
#include "mcp2515.h"


// =============================== //
// ===== Registers and Masks ===== //
// =============================== //

// configuration registers
static const uint8_t CNF3 = 0x28;
static const uint8_t CNF2 = 0x29;
static const uint8_t CNF1 = 0x2A;

// MCP2515 configuration for 16 MHz clock and 250 kbit/s bitrate
// Chapter 5.0 Bit Timing in MCP2515 datasheet
// and/or https://kvaser.com/support/calculators/bit-timing-calculator/.
static const uint8_t MCP_16MHz_250kbPS_CFG1 = 0x41;
static const uint8_t MCP_16MHz_250kbPS_CFG2 = 0xF1;
static const uint8_t MCP_16MHz_250kbPS_CFG3 = 0x85;

// MCP2515 normal operation mode
static const uint8_t OPMODE_NORMAL = 0x00;

// MCP2515 instruction set
static const uint8_t INSTRUCTION_WRITE       = 0x02;
static const uint8_t INSTRUCTION_READ        = 0x03;
static const uint8_t INSTRUCTION_BIT_MODIFY  = 0x05;
static const uint8_t INSTRUCTION_READ_STATUS = 0xA0;

// MCP2515 status mask
static const uint8_t STATUS_RX0 = 0x01;

// MCP2515 tx transmit status mask
static const uint8_t MCP_TXREQ = 0x08;

// MCP2515 tx buffer registers
static const uint8_t MCP_TXRTSCTRL = 0x0D;		// only modifiable in **configuration mode**
#define MCP_TXBnCTRL(n) (((3+n) << 4))
#define MCP_TXBnSIDH(n) (((3+n) << 4) | 1)
#define MCP_TXBnSIDL(n) (((3+n) << 4) | 2)
#define MCP_TXBnEID8(n) (((3+n) << 4) | 3)
#define MCP_TXBnEID0(n) (((3+n) << 4) | 4)
#define MCP_TXBnDLC(n)  (((3+n) << 4) | 5)
#define MCP_TXBnDm(n,m) (((3+n) << 4) | (6+m))

// MCP2515 rx buffer registers
#define MCP_RXBnCTRL(n) (((6+n) << 4))
#define MCP_RXBnSIDH(n) (((6+n) << 4) | 1)
#define MCP_RXBnSIDL(n) (((6+n) << 4) | 2)
#define MCP_RXBnEID8(n) (((6+n) << 4) | 3)
#define MCP_RXBnEID0(n) (((6+n) << 4) | 4)
#define MCP_RXBnDLC(n)  (((6+n) << 4) | 5)
#define MCP_RXBnDm(n,m) (((6+n) << 4) | (6+m))

// flags and interrupt registers
static const uint8_t CANINTE = 0x2B;
static const uint8_t CANINTF = 0x2C;

// common flags for the flag/interrupt registers
static const uint8_t CANINT_RX = (1 << 0) | (1 << 1);
static const uint8_t CANINT_TX = (1 << 2);

// control and status registers
static const uint8_t CANSTAT = 0x0E;
static const uint8_t CANCTRL = 0x0F;
// OPMOD mask for CANSTAT register
static const uint8_t CANSTAT_OPMOD = 0xE0;
// REQOP mask for CANCTRL register
static const uint8_t CANCTRL_REQOP = 0xE0;



// ========================================== //
// ===== Primitive register IO routines ===== //
// ========================================== //

/** Read n consecutive registers starting from the specified one. */
static void mcp2515_read_regs(uint8_t reg, uint8_t values[], const uint8_t n) {
	spi_begin_transaction();
	spi_transfer_one(INSTRUCTION_READ);
	spi_transfer_one(reg);
	for (uint8_t i = 0; i < n; i++) {
		// during transaction, address pointer is automatically incremented after each byte transfer.
		values[i] = spi_transfer_one(0x00);
	}
	spi_end_transaction();
}

/** Read the value of a single register. */
static uint8_t mcp2515_read_reg(uint8_t reg) {
	uint8_t ret = 0;
	mcp2515_read_regs(reg, &ret, 1);
	return ret;
}

/** Write values to n consecutive registers starting from the specified one. */
static void mcp2515_write_regs(uint8_t reg, const uint8_t values[], const uint8_t n) {
	spi_begin_transaction();
	spi_transfer_one(INSTRUCTION_WRITE);
	spi_transfer_one(reg);
	for (uint8_t i = 0; i < n; i++) {
		spi_transfer_one(values[i]);
	}
	spi_end_transaction();
}

/** Write a value to a single register. */
static void mcp2515_write_reg(uint8_t reg, const uint8_t value) {
	mcp2515_write_regs(reg, &value, 1);
}

/** Modify individual bits of a register according to mask. */
static void mcp2515_modify_reg(uint8_t reg, const uint8_t mask, const uint8_t data) {
	spi_begin_transaction();
	spi_transfer_one(INSTRUCTION_BIT_MODIFY);
	spi_transfer_one(reg);
	spi_transfer_one(mask);
	spi_transfer_one(data);
	spi_end_transaction();
}

/** Read the status of the MCP2515, including RX and TX buffers. */
static uint8_t mcp2515_read_status(void) {
	uint8_t ret = 0;
	spi_begin_transaction();
	spi_transfer_one(INSTRUCTION_READ_STATUS);
	ret = spi_transfer_one(0x00);
	spi_end_transaction();
	return ret;
}


// =============================== //
// ===== MCP config routines ===== //
// =============================== //

/** Initialize the MCP2515 CAN controller. Should be called after initializing GPIO and SPI. */
void mcp2515_init(void) {
	// no need to reset MCP2515 here as a hardware reset is done during boot.
	// MCP2515 automatically enters config mode after hardware reset.

	// set the bitrate configuration registers
	mcp2515_write_reg(CNF1, MCP_16MHz_250kbPS_CFG1);
	mcp2515_write_reg(CNF2, MCP_16MHz_250kbPS_CFG2);
	mcp2515_write_reg(CNF3, MCP_16MHz_250kbPS_CFG3);

	// do not filter messages. Allow rollover of RXB0 to RXB1.
	mcp2515_write_reg(MCP_RXBnCTRL(0), 0x64);
	mcp2515_write_reg(MCP_RXBnCTRL(1), 0x60);

	// enable CAN interrupts on CANbus controller side
	uint32_t mask = CANINT_RX | CANINT_TX;
	mcp2515_modify_reg(CANINTE, mask, mask);

	// start MCP2515 by setting operation mode to normal
	mcp2515_modify_reg(CANCTRL, CANCTRL_REQOP, OPMODE_NORMAL);
	while ((mcp2515_read_reg(CANSTAT) & CANSTAT_OPMOD) != OPMODE_NORMAL); // wait until mode is set
}

/** Report and drop a frame if RX0 is full. */
int mcp2515_fakerecv() {
	if (!(mcp2515_read_status() & STATUS_RX0)) return 0;
	mcp2515_write_reg(CANINTF, 0); // fake confirm receipt of frame
	return 1;
}


// ================================================ //
// ===== MCP IO Status and Interrupt Routines ===== //
// ================================================ //

bool mcp2515_transmit_ready() {
	return !(mcp2515_read_reg(MCP_TXBnCTRL(0)) & MCP_TXREQ);
}
bool mcp2515_receive_ready_direct() {
	return (mcp2515_read_status() & STATUS_RX0);
}

static bool can_rx_pending = false;
bool mcp2515_receive_ready() {
	return can_rx_pending;
}
void mcp2515_update_receive_ready() {
	uint8_t canintf = mcp2515_read_reg(CANINTF);
	if (canintf & CANINT_RX) { can_rx_pending = true; }
}

void mcp2515_clr_interrupt(io_t mode) {
	// clear interrupt flag bit
	switch (mode) {
		case io_t::RX: mcp2515_modify_reg(CANINTF, CANINT_RX, 0); break;
		case io_t::TX: mcp2515_modify_reg(CANINTF, CANINT_TX, 0); break;
		default: break;
	}
}


// ========================================= //
// ===== Primitive Marklin IO routines ===== //
// ========================================= //

void mcp2515_transmit_frame(MarklinFrame& frame) {
	// write the 29+4 header bits
	uint8_t sidh = ((frame.prio & 0x0F) << 4)		// sidh[7:4] <-- prio[3:0]
				 | ((frame.cmd & 0xF0) >> 4);		// sidh[3:0] <-- cmd[7:4]

	uint8_t sidl = ((frame.cmd & 0x0E) << 4)		// sidl[7:5] <-- cmd[3:1]
				 | (1 << 3)							// sidl[3:3] <-- 1 			// EXIDE
				 | ((frame.cmd & 0x01) << 1)		// sidl[1:1] <-- cmd[0:0]
				 | ((frame.res) ? 1 : 0);			// sidl[0:0] <-- res

	uint8_t eid8 = ((frame.hash & 0xFF00) >> 8);	// eid8[7:0] <-- hash[15:8]
	uint8_t eid0 = ((frame.hash & 0x00FF));			// eid0[7:0] <-- hash[7:0]
	uint8_t dlc  = frame.dlc;						// // RTR bit not set (data frame)

	// populate header bits to registers
	mcp2515_write_reg(MCP_TXBnSIDH(0), sidh);
	mcp2515_write_reg(MCP_TXBnSIDL(0), sidl);
	mcp2515_write_reg(MCP_TXBnEID8(0), eid8);
	mcp2515_write_reg(MCP_TXBnEID0(0), eid0);
	mcp2515_write_reg(MCP_TXBnDLC(0), dlc);

	// populate data bytes
	if (dlc > CAN_DATA_BYTES) { dlc = CAN_DATA_BYTES; }
	mcp2515_write_regs(MCP_TXBnDm(0,0), frame.data, dlc);

	// conclude and send by modifying control bits
	mcp2515_modify_reg(MCP_TXBnCTRL(0), MCP_TXREQ, MCP_TXREQ);
}

MarklinFrame mcp2515_receive_frame(void) {
	// read the registers containing the header bits
	uint8_t sidh = mcp2515_read_reg(MCP_RXBnSIDH(0));
	uint8_t sidl = mcp2515_read_reg(MCP_RXBnSIDL(0));
	uint8_t eid8 = mcp2515_read_reg(MCP_RXBnEID8(0));
	uint8_t eid0 = mcp2515_read_reg(MCP_RXBnEID0(0));
	uint8_t dlc  = mcp2515_read_reg(MCP_RXBnDLC(0));

	// extract frame header fields
	MarklinFrame frame;
	frame.prio = ((sidh & 0xF0) >> 4);	// prio[3:0]  <-- sidh[7:4]
	frame.cmd  = ((sidh & 0x0F) << 4)	// cmd[7:4]   <-- sidh[3:0]
			   | ((sidl & 0xE0) >> 4)	// cmd[3:1]   <-- sidl[7:5]
			   | ((sidl & 0x02) >> 1);	// cmd[0:0]   <-- sidl[1:1]
	frame.res  = (sidl & 0x01);			// res        <-- sidl[0:0]
	frame.hash = (eid8 << 8)			// hash[15:8] <-- eid8[7:0]
			   | (eid0);				// hash[7:0]  <-- eid0[7:0]
	frame.dlc  = (dlc & 0x0F); 			// // dodge RTR bit, in case

	// extract frame data
	dlc = frame.dlc;
	if (dlc > CAN_DATA_BYTES) { dlc = CAN_DATA_BYTES; }
	mcp2515_read_regs(MCP_RXBnDm(0,0), frame.data, dlc);

	// conclude by confirming receipt of frame
	// mcp2515_modify_reg(CANINTF, CANINT_RX, 0);
	can_rx_pending = false;
	return frame;
}
