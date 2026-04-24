#pragma once

#include <stdint.h>
#include "containers/buffer.h"
#include "system/devices/mcp2515.h"
#include "meta.h"


// ======================= //
// === Train Constants === //
// ======================= //

// specific mapping values
constexpr const uint16_t MRK_HASH     = 0xC300;
constexpr const uint16_t MRK_MM_BASE  = 0x3000;
constexpr const uint16_t MRK_DCC_BASE = 0xC000;

// priority codes
constexpr const uint8_t MRK_PRIO_SYS  = 0x01;
constexpr const uint8_t MRK_PRIO_FEED = 0x02;
constexpr const uint8_t MRK_PRIO_LSTP = 0x03;
constexpr const uint8_t MRK_PRIO_NORM = 0x04;

// command byte values, in CAN-ID
constexpr const uint8_t MRK_SYS       = 0X00;
constexpr const uint8_t MRK_LOK_DISC  = 0X01;
constexpr const uint8_t MRK_MFX_BIND  = 0X02;
constexpr const uint8_t MRK_MFX_VERF  = 0X03;

constexpr const uint8_t MRK_LOC_SPD   = 0X04;
constexpr const uint8_t MRK_LOC_DIR   = 0X05;
constexpr const uint8_t MRK_LOC_FUNC  = 0X06;

constexpr const uint8_t MRK_ACC_SW    = 0X0B;
constexpr const uint8_t MRK_S88_EVENT = 0X11;


// ====================== //
// === Modifier Types === //
// ====================== //

// System command values
enum class mrk_sys_t {
	STOP=0, GO, HALT, EMERGENCY, CYCLE,
};

// Train direction options
enum class mrk_dir_t {
	SAME=0, FRWD, BKWD, FLIP,
};

// On/off values, as opposed to boolean
enum class mrk_val_t { OFF=0, ON };

// Speed level conversion between (0-14) and (0-1000) systems
enum class mrk_step_t {
	S0=0, S1, S2, S3, S4, S5, S6, S7,
	S8, S9, S10, S11, S12, S13, S14
};

// Utility routines
uint16_t mrk_step_to_level(mrk_step_t step);
mrk_step_t mrk_level_to_step(uint16_t level);
bool mrk_is_matching_ack(MarklinFrame& req, MarklinFrame& res);


// ================================== //
// === Marklin control primitives === //
// ================================== //

// Train commands
MarklinFrame marklin_cmd_tr(uint32_t train, uint16_t level);
MarklinFrame marklin_cmd_tr(uint32_t train, mrk_step_t step);
MarklinFrame marklin_cmd_dir(uint32_t train, mrk_dir_t dir);
MarklinFrame marklin_cmd_fn(uint32_t train, uint8_t fn, mrk_val_t val);

// Track commands
MarklinFrame marklin_cmd_sw(uint32_t turnout, sw_posn_t posn);
MarklinFrame marklin_cmd_sys(mrk_sys_t cmd);
