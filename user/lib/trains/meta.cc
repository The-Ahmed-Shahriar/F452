#include "syscalls.h"
#include "meta.h"


// ================================= //
// ===== Sensor Identification ===== //
// ================================= //

sens_t::sens_t() : id(1), bank(BANK_A), number(1), state(SENS_OFF) {}

sens_t::sens_t(uint16_t id, sens_val_t state) {
	this->id = id;
	this->bank = static_cast<sens_bank_t>(BANK_A + (id-1)/NUM_SENS_IDS);
	this->number = 1 + (id-1)%NUM_SENS_IDS;
	this->state = state;
}

sens_t::sens_t(sens_bank_t bank, uint8_t number, sens_val_t state) {
	this->id = (static_cast<char>(bank)-BANK_A)*NUM_SENS_IDS + number;
	this->bank = bank;
	this->number = number;
	this->state = state;
}


// ================================ //
// ===== State Initialization ===== //
// ================================ //

/**
 * train number -> mapping index
 * returns NUM_TRAINS for unrecognized train number
 */
int TRAIN_ID(uint32_t tid) {
	switch (tid) {
		case 10: return 0;
		case 12: return 1;
		case 13: return 2;
		case 14: return 3;
		case 15: return 4;
		case 17: return 5;
		case 18: return 6;
		case 55: return 7;
		default: return NUM_TRAINS;
	}
}

TrackMeta::TrackMeta() {
	for (int tid = 0; tid < NUM_TRAINS+1; ++tid) 	{ tr_step[tid] = 0; }
	for (int sid = 0; sid < NUM_SWITCHES_S; ++sid) 	{ sw_posn_s[sid] = SW_CURVED; }
	for (int sid = 0; sid < NUM_SWITCHES_D; ++sid)	{ sw_posn_d[sid] = SW_CURVED; }
	for (int bid = 0; bid < NUM_SENS_BNK; ++bid)
		for (int id = 0; id < NUM_SENS_IDS; ++id) 	{ sens[bid][id] = SENS_OFF; }
	tr_mod = sw_mod = sens_mod = false;
}


// ============================== //
// ===== Track State Access ===== //
// ============================== //

uint16_t TrackMeta::get_tr_step(uint32_t tid) const { return tr_step[TRAIN_ID(tid)]; }
sw_posn_t TrackMeta::get_sw_posn(uint32_t sid) const {
	switch (sid) {
		case SW_0_0: case SW_0_1:
		case SW_1_0: case SW_1_1:
			return sw_posn_d[sid-static_cast<int>(SW_0_0)];
	}
	if (sid > NUM_SWITCHES_S) { return SW_CURVED; }
	return sw_posn_s[sid-1];
}
sens_val_t TrackMeta::get_sens(uint16_t s) const {
	s -= 1;
	int bank = s / NUM_SENS_IDS;
	uint8_t id = s % NUM_SENS_IDS;
	return sens[bank][id];
}
sens_val_t TrackMeta::get_sens(sens_bank_t bank, uint8_t id) const { return sens[bank-'A'][id-1]; }
int TrackMeta::get_sens_hist(sens_t sensbuf[], int timesbuf[]) {
	int idx;
	for (idx = 0; idx < CAP; ++idx) {
		if (sens_history.empty()) { break; }
		sensbuf[idx] = sens_history.pop_back();
		timesbuf[idx] = sens_times.pop_back();
	}
	return idx;
}


// ================================= //
// ===== Track State Modifiers ===== //
// ================================= //

void TrackMeta::set_tr_step(uint32_t tid, uint16_t step) {
	tr_step[TRAIN_ID(tid)] = step; tr_mod = true;
}
void TrackMeta::set_sw_posn(uint32_t sid, sw_posn_t posn) {
	// special double switch changes
	if (sid >= SW_0_0 && sid <= SW_1_1 && posn == SW_CURVED) {
		sw_mod = true;
		switch (sid) {
			case SW_0_0: sw_posn_d[0] = SW_CURVED; sw_posn_d[1] = SW_STRAIGHT; return;
			case SW_0_1: sw_posn_d[1] = SW_CURVED; sw_posn_d[0] = SW_STRAIGHT; return;
			case SW_1_0: sw_posn_d[2] = SW_CURVED; sw_posn_d[3] = SW_STRAIGHT; return;
			case SW_1_1: sw_posn_d[3] = SW_CURVED; sw_posn_d[2] = SW_STRAIGHT; return;
		}
	}

	// regular switch changes
	if (sid >= SW_0_0 && sid <= SW_1_1) { sw_posn_d[sid-SW_0_0] = posn; }
	else if (sid > NUM_SWITCHES_S) 		{ return; }
	else 								{ sw_posn_s[sid-1] = posn; }
	sw_mod = true;
}
void TrackMeta::set_sens(uint16_t s, sens_val_t val) {
	int bank = (s-1) / NUM_SENS_IDS;
	uint8_t id = (s-1) % NUM_SENS_IDS;
	if (sens[bank][id] == val) { return; } 	// do nothing, value didn't change
	sens[bank][id] = val;
	sens_mod = true;

	// update latest sensor history
	if (sens_history.full()) {
		sens_history.pop_back();
		sens_times.pop_back();
	}
	sens_history.push_front(sens_t(s, val));
	sens_times.push_front(Time());
}
void TrackMeta::set_sens(sens_bank_t bank, uint8_t id, sens_val_t val) {
	int bid = bank-'A'; id -= 1;
	if (sens[bid][id] == val) { return; } 	// do nothing, value didn't change
	sens[bid][id] = val;
	sens_mod = true;
	
	// update latest sensor history
	if (sens_history.full()) {
		sens_history.pop_back();
		sens_times.pop_back();
	}
	sens_history.push_front(sens_t(bank, id, val));
	sens_times.push_front(Time());
}


// ========================================== //
// ===== Track State Modification Flags ===== //
// ========================================== //

bool TrackMeta::tr_modified() const   { return tr_mod; }
bool TrackMeta::sw_modified() const   { return sw_mod; }
bool TrackMeta::sens_modified() const { return sens_mod; }

void TrackMeta::tr_reset()   { tr_mod = false; }
void TrackMeta::sw_reset()   { sw_mod = false; }
void TrackMeta::sens_reset() { sens_mod = false; }
