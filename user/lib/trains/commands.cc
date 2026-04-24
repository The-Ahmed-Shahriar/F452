#include "system/devices/uart.h"
#include "commands.h"


// ========================== //
// ===== Train commands ===== //
// ========================== //

// step: 0-1000
MarklinFrame marklin_cmd_tr(uint32_t train, uint16_t level) {
	// construct and send frame as usual
	MarklinFrame frame;
	frame.prio = MRK_PRIO_NORM;
	frame.cmd = MRK_LOC_SPD;
	frame.res = false;
	frame.hash = MRK_HASH;
	frame.dlc = 6;

	frame.data[0] = ((train & 0xFF000000) >> 24);
	frame.data[1] = ((train & 0x00FF0000) >> 16);
	frame.data[2] = ((train & 0x0000FF00) >> 8);
	frame.data[3] = (train & 0x000000FF);
	frame.data[4] = ((level & 0x0300) >> 8);
	frame.data[5] = (level & 0x00FF);
	
	return frame;
}

// step: 0-1000
MarklinFrame marklin_cmd_tr(uint32_t train, mrk_step_t step) {
	return marklin_cmd_tr(train, mrk_step_to_level(step));
}

MarklinFrame marklin_cmd_dir(uint32_t train, mrk_dir_t dir) {
	// construct and send frame as usual
	MarklinFrame frame;
	frame.prio = MRK_PRIO_NORM;
	frame.cmd = MRK_LOC_DIR;
	frame.res = false;
	frame.hash = MRK_HASH;
	frame.dlc = 5;

	frame.data[0] = ((train & 0xFF000000) >> 24);
	frame.data[1] = ((train & 0x00FF0000) >> 16);
	frame.data[2] = ((train & 0x0000FF00) >> 8);
	frame.data[3] = (train & 0x000000FF);
	frame.data[4] = static_cast<uint8_t>(dir);
	
	return frame;
}

MarklinFrame marklin_cmd_fn(uint32_t train, uint8_t fn, mrk_val_t val) {
	// construct and send frame as usual
	MarklinFrame frame;
	frame.prio = MRK_PRIO_NORM;
	frame.cmd = MRK_LOC_FUNC;
	frame.res = false;
	frame.hash = MRK_HASH;
	frame.dlc = 6;

	frame.data[0] = ((train & 0xFF000000) >> 24);
	frame.data[1] = ((train & 0x00FF0000) >> 16);
	frame.data[2] = ((train & 0x0000FF00) >> 8);
	frame.data[3] = (train & 0x000000FF);
	frame.data[4] = fn;
	frame.data[5] = static_cast<uint8_t>(val);
	
	return frame;
}


// ========================== //
// ===== Track commands ===== //
// ========================== //

MarklinFrame marklin_cmd_sw(uint32_t turnout, sw_posn_t posn) {
	// compute switch id
	uint32_t can_sid = MRK_MM_BASE + turnout - 1;

	// construct and send frame as usual
	MarklinFrame frame;
	frame.prio = MRK_PRIO_NORM;
	frame.cmd = MRK_ACC_SW;
	frame.res = false;
	frame.hash = MRK_HASH;
	frame.dlc = 6;

	frame.data[0] = ((can_sid & 0xFF000000) >> 24);
	frame.data[1] = ((can_sid & 0x00FF0000) >> 16);
	frame.data[2] = ((can_sid & 0x0000FF00) >> 8);
	frame.data[3] = (can_sid & 0x000000FF);
	frame.data[4] = (uint8_t)(posn == SW_STRAIGHT);
	frame.data[5] = 1;
	
	return frame;
}

// Send a CS3 module system command (0x00)
MarklinFrame marklin_cmd_sys(mrk_sys_t cmd) {
	// construct and send frame as usual
	MarklinFrame frame;
	frame.prio = MRK_PRIO_SYS;
	frame.cmd = MRK_SYS;
	frame.res = false;
	frame.hash = MRK_HASH;
	frame.dlc = 5;

	frame.data[0] = 0x00;
	frame.data[1] = 0x00;
	frame.data[2] = 0x00;
	frame.data[3] = 0x00;
	frame.data[4] = static_cast<uint8_t>(cmd);
	
	return frame;
}


// =================== //
// ===== Utility ===== //
// =================== //

uint16_t mrk_step_to_level(mrk_step_t step) {
	if (step == mrk_step_t::S0) { return 0; }
	return (77 * (static_cast<int>(step) - 1) + 1);
}

mrk_step_t mrk_level_to_step(uint16_t level) {
	if (level <= 0) { return mrk_step_t::S0; }
	if (level > 1000) { return mrk_step_t::S14; }
	return static_cast<mrk_step_t>(((level-1+38) / 77) + 1);
}

// Marklinframe comparison
bool mrk_is_matching_ack(MarklinFrame& req, MarklinFrame& res) {
	if (req.res || !res.res) { return false; }
	if (req.cmd != res.cmd) { return false; }
	if (req.dlc != res.dlc) { return false; }
	int count = (req.cmd == MRK_LOC_DIR) ? req.dlc-1 : req.dlc;
	for (int i = 0; i < count; ++i)
		if (req.data[i] != res.data[i]) { return false; }
	return true;
}
