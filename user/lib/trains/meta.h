#pragma once

#include <stdbool.h>
#include <stdint.h>
#include "containers/buffer.h"


// ========================= //
// === Track Config Data === //
// ========================= //

constexpr const int NUM_TRAINS = 8;
constexpr const int NUM_SWITCHES = 22;
constexpr const int NUM_SWITCHES_S = 18;
constexpr const int NUM_SWITCHES_D = 4;
constexpr const int NUM_SENS = 80;
constexpr const int NUM_SENS_BNK = 5;
constexpr const int NUM_SENS_IDS = 16;
constexpr const int MAX_SENS_TRIG = 10;

// Train number mapping
constexpr const uint32_t TRAINS[NUM_TRAINS] = {10, 12, 13, 14, 15, 17, 18, 55};
int TRAIN_ID(uint32_t tid);	// mapping (without hash maps lol)


// ======================== //
// === Track Data Types === //
// ======================== //

// Specific ids of double middle switches
typedef enum sw_double_t {
	SW_0_0 = 153,
	SW_0_1,
	SW_1_0,
	SW_1_1,
} sw_double_t;

// Switch positions
typedef enum sw_posn_t {
	SW_CURVED='C',
	SW_STRAIGHT='|',
} sw_posn_t;

// Sensor activation values
typedef enum sens_val_t {
	SENS_OFF='.',
	SENS_ON='X',
} sens_posn_t;

// Bank identification
typedef enum sens_bank_t {
	BANK_A='A',
	BANK_B,
	BANK_C,
	BANK_D,
	BANK_E,
} sens_bank_t;

// Sensor identification type
struct sens_t {
	uint16_t id;
	sens_bank_t bank;
	uint8_t number;
	sens_val_t state;
  public:
  	sens_t();
	sens_t(uint16_t id, sens_val_t state=SENS_OFF);
	sens_t(sens_bank_t bank, uint8_t number, sens_val_t state=SENS_OFF);
};


// ======================= //
// === Track Meta Data === //
// ======================= //

class TrackMeta {
  public:
	static const int CAP = 10;

  private:
	// Data storage
	uint16_t tr_step[NUM_TRAINS+1];					// train speed steps; support 1 extra train (unsafe) just in case
	sw_posn_t sw_posn_s[NUM_SWITCHES_S];			// single switch positions
	sw_posn_t sw_posn_d[NUM_SWITCHES_D];			// double switch positions
	sens_val_t sens[NUM_SENS_BNK][NUM_SENS_IDS];	// sensor conditions
	Buffer<sens_t,CAP> sens_history;				// recently triggered sensors history
	Buffer<int,CAP> sens_times;					// trigger time for sensors history

	// Modified flags for polling
	bool tr_mod;
	bool sw_mod;
	bool sens_mod;

  public:
	TrackMeta(TrackMeta&)=default;
	TrackMeta();

	// Data accessor methods (all id params start counting at 1)
	uint16_t get_tr_step(uint32_t train) const;
	sw_posn_t get_sw_posn(uint32_t turnout) const;
	sens_val_t get_sens(uint16_t sensor) const;
	sens_val_t get_sens(sens_bank_t bank, uint8_t number) const;
	int get_sens_hist(sens_t sensbuf[], int timesbuf[]);	// flush the sensor history buffer
	
	// Data modifier methods (all id params start counting at 1)
	void set_tr_step(uint32_t train, uint16_t step);
	void set_sw_posn(uint32_t turnout, sw_posn_t posn);
	void set_sens(uint16_t sensor, sens_val_t val);
	void set_sens(sens_bank_t bank, uint8_t number, sens_val_t val);

	// Data modifier flag methods
	bool tr_modified() const;
	bool sw_modified() const;
	bool sens_modified() const;

	void tr_reset();
	void sw_reset();
	void sens_reset();
}; // TrackState
