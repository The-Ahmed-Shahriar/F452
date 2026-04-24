#include "terminal.h"
#include "uiserver.h"


// =============================== //
// ===== Timing Display Task ===== //
// =============================== //

// completely asynchronous
task(UITiming,
	int ticks;
	int tenths, seconds, minutes;
	char pad_minutes, pad_seconds;

	const Float T1 = Float(50);
	const Float T2 = Float(90);
	const Float T3 = Float(99);
	Float idletime;
	char idlebuf[Float::STRLEN];

	// helper print methods
	void print_idle() {
		// update every second (ten iterations)
		static const int CAP = 10;
		static int counter = 0;
		if (++counter < CAP) { return; }
		counter = 0;

		// parse into a nice float and formatting
		idletime = Float::fromRaw(IdleTime())*100;
		idletime.toStr(idlebuf, 2);
		const char* color = (idletime < T1) ? C_RED   : (idletime < T2) ? C_YELLOW
						  : (idletime < T3) ? C_GREEN : C_PURPLE;

		// print idle time
		PosnPrintf(UI_IDLE_POSN, "        ");
		PosnPrintf(UI_IDLE_POSN, "%s%s%%%s", color, idlebuf, C_RESET);
	}
	void print_time() {
		PosnPrintf(
			UI_CLOCK_POSN, "%s%s%c%d:%c%d.%d%s",
			UI_CLR_LINE, C_CYAN,
			pad_minutes, minutes,
			pad_seconds, seconds,
			tenths, C_RESET
		);
	}

	// main periodic logic
	void main() {
		for (;;) {
			ticks += 10;
			DelayUntil(ticks);
			print_idle();

			// update tenths
			tenths = (tenths + 1) % 10;
			if (tenths > 0) { print_time(); continue; }
			
			// update seconds
			seconds = (seconds + 1) % 60;
			if (seconds == 10) { pad_seconds = '\0'; }
			if (seconds > 0) { print_time(); continue; }
			pad_seconds = '0';
			
			// update minutes
			minutes = (minutes + 1) % 60;
			if (minutes == 10) { pad_minutes = '\0'; }
			print_time();
		}
	}

  public:
	UITiming() : ticks(Time()) {
		NameTask("UI: Timing");

		tenths = (ticks / 10) % 10;
		seconds = (ticks / 100) % 60;
		minutes = (ticks / 100) / 60;

		pad_minutes = (minutes < 10) ? '0' : '\0';
		pad_seconds = (seconds < 10) ? '0' : '\0';
	}
); // UITiming


// ==================================== //
// ===== Train Speed Display Task ===== //
// ==================================== //

task(UITrain,
	void main() {
		const int server_tid = MyParentTid();
		const int col_start = 11, row = 8;
		const int L1 = mrk_step_to_level(mrk_step_t::S6);
		const int L2 = mrk_step_to_level(mrk_step_t::S11);
		const char* color;
		int level;
		UIMessage msg = {uicall_t::Train};

		// clear full train line first for simplicity
		PosnPrintf(row, col_start, "%s", UI_CLR_LINE);

		for (;;) {
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& meta = *msg.meta;

			for (int i = 0; i < NUM_TRAINS; ++i) {
				level = meta.get_tr_step(TRAINS[i]);
				color = (level == 0) ? C_WHITE
					  : (level < L1) ? C_RED
					  : (level < L2) ? C_GREEN
					  : C_YELLOW;
				PosnPrintf(
					row, col_start + i*6, "%c%c%c%s%u%s",
					(level < 10) ? ' ' : '\0',
					(level < 100) ? ' ' : '\0',
					(level < 1000) ? ' ' : '\0',
					color, level, C_RESET
				);
			}
			meta.tr_reset();
		}
	}
  public:
	UITrain() { NameTask("UI: Train"); }
); // UITrain


// ======================================= //
// ===== Switch/Turnout Display Task ===== //
// ======================================= //

task(UITurnout,
	void main() {
		const char* color;
		sw_posn_t posn;
		const int server_tid = MyParentTid();
		UIMessage msg = {uicall_t::Turnout};
		for (;;) {
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& meta = *msg.meta;

			// single switches
			for (int row = 0; row < 2; ++row)
			for (int sid = 1; sid <= 9; ++sid) {
				posn = meta.get_sw_posn(sid+9*row);
				color = (posn == SW_CURVED) ? C_CYAN : C_YELLOW;
				PosnPrintf(
					UI_SW_TB_ROW[row], 5*sid, "%s%c%s",
					color, static_cast<char>(posn), C_RESET
				);
			}

			// double switches
			for (int sid = 0; sid < 4; ++sid) {
				posn = meta.get_sw_posn(SW_0_0+sid);
				color = (posn == SW_CURVED) ? C_CYAN : C_YELLOW;
				PosnPrintf(
					UI_SW_TB_ROW[2], 6*sid+5, "%s%c%s",
					color, static_cast<char>(posn), C_RESET
				);
			}
			meta.sw_reset();
		}
	}
  public:
	UITurnout() { NameTask("UI: Turnout"); }
); // UITurnout


// ================================ //
// ===== Sensors Display Task ===== //
// ================================ //

task(UISensor,
	const char* CHAR_ON = "\033[33mX\033[0m";
	const char* CHAR_OFF = ".";
	UIMessage msg;
	sens_t sensbuf[TrackMeta::CAP];
	int timesbuf[TrackMeta::CAP];

	const char* sens(sens_bank_t bank, uint16_t id) {
		sens_val_t val = msg.meta->get_sens(bank, id);
		return (val == SENS_ON) ? "\033[33mX\033[0m" : ".";
	}
	
	void main() {
		const int server_tid = MyParentTid();
		sens_bank_t bank;
		sens_val_t val;
		int row, col;
		for (;;) {
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& meta = *msg.meta;
			
			// Print sensor table
			for (char ch_bank = BANK_A; ch_bank <= BANK_E; ++ch_bank) {
				bank = static_cast<sens_bank_t>(ch_bank);
				row = UI_SENS_TB_ROW_INIT + (ch_bank - BANK_A);
				for (int num = 1; num <= NUM_SENS_IDS; ++num) {
					col = UI_SENS_TB_COL_INIT + num*3 - 1;
					val = msg.meta->get_sens(bank, num);
					PosnPrintf(row, col, "%s", (val == SENS_ON) ? CHAR_ON : CHAR_OFF);
				}
			}

			// Flush sensor history buffer
			int count = meta.get_sens_hist(sensbuf, timesbuf);
			for (int i = 0; i < count; ++i) {
				const char* color = (sensbuf[i].state == SENS_ON) ? C_GREEN : C_RED;
				const char* symbol = (sensbuf[i].state == SENS_ON) ? UI_SENS_ON : UI_SENS_OFF;
				PosnPrintf(
					UI_SENS_HIST_POSN, "[%d] %c%u %s%s%s\n\r",
					timesbuf[i], sensbuf[i].bank, sensbuf[i].number,
					color, symbol, C_RESET
				);
			}
			meta.sens_reset();
		}
	}
  public:
	UISensor() : msg(uicall_t::Sensor) { NameTask("UI: Sensor"); }
);


// ================================ //
// ===== UI Server Components ===== //
// ================================ //

void UIServer::receive() {
	Receive<UIMessage>(&stid, msg, message_t::UI_SERVER);
}
void UIServer::process() {
	// dispatch update
	switch (msg.id) {
		case uicall_t::Data: 	uicall_Data(); break;
		case uicall_t::Train: 	train_ready = true; break;
		case uicall_t::Turnout: turnout_ready = true; break;
		case uicall_t::Sensor: 	sensor_ready = true; break;
		default: break;		// ignore
	}

	// unblock data courier
	if (train_ready && turnout_ready && sensor_ready) { reply(courier_tid); }
}
void UIServer::reply(int rtid) {
	Reply<UIMessage>(rtid, rp, message_t::UI_SERVER);
}

void UIServer::uicall_Data() {
	// stabilize local trackstate
	if (msg.meta == nullptr) { return; }
	if (courier_tid < 0) { courier_tid = stid; }
	rp = msg;

	// dismiss each worker as feasible
	static bool sensor_first = true;
	if (train_ready && msg.meta->tr_modified()) {
		train_ready = false;
		rp.id = uicall_t::Train;
		reply(worker_train->Tid());
	}
	if (turnout_ready && msg.meta->sw_modified()) {
		turnout_ready = false;
		rp.id = uicall_t::Turnout;
		reply(worker_turnout->Tid());
	}
	if (sensor_ready && (sensor_first || msg.meta->sens_modified())) {
		sensor_ready = false;
		sensor_first = false;
		rp.id = uicall_t::Sensor;
		reply(worker_sensor->Tid());
	}
}

// ========================== //
// ===== UI Server Data ===== //
// ========================== //

// Global Marklin Server instance
UIServer& ui_server() {
	static UIServer* uis = Create<UIServer, SERVER_PRIO>();
	return *uis;
}

// Marklin server constructor, with support for singleton global state
UIServer::UIServer() : Super(UI_SERVER_NAME) {
	NameTask("UIServer");

	// draw ui board first
	init();

	// intercept data courier starting message
	receive();
	Assert(msg.id == uicall_t::Data, "");
	courier_tid = stid;

	// initialize trains UI worker 
	worker_train = Create<UITrain,SERVER_PRIO-1>();
	Assert((worker_train != nullptr), "Failed to create UI train worker!");
	receive();
	Assert(msg.id == uicall_t::Train, "rendezvous failure for UI train worker!");

	// initialize turnouts UI worker 
	worker_turnout = Create<UITurnout,SERVER_PRIO-1>();
	Assert((worker_turnout != nullptr), "Failed to create UI turnout worker!");
	receive();
	Assert(msg.id == uicall_t::Turnout, "rendezvous failure for UI turnout worker!");

	// initialize sensors UI worker 
	worker_sensor = Create<UISensor,SERVER_PRIO-1>();
	Assert((worker_sensor != nullptr), "Failed to create UI sensor worker!");
	receive();
	Assert(msg.id == uicall_t::Sensor, "rendezvous failure for UI sensor worker!");

	// initialize asynchronous timing UI worker 
	Create<UITiming,UI_PRIO>();

	// set flags initially
	train_ready = true;
	turnout_ready = true;
	sensor_ready = true;

	// resume courier
	reply(courier_tid);
}

UIMessage::UIMessage(uicall_t id, TrackMeta* meta) : id(id), meta(meta) {}


// =============================== //
// ===== UI Server Interface ===== //
// =============================== //

void UIServer::Data(UIMessage& req) {
	Send<UIMessage,UIMessage>(Tid(), req, req, message_t::UI_SERVER);
}

void UIServer::PrintStatus() {
	Printf(UI_CMD_STAT_POSN, "%s>", UI_CLR_LINE);
}

void UIServer::PrintStatus(const char* cause, const char* color, const char* msg) {
	PosnPrintf(
		UI_CMD_STAT_POSN, "%s> %s%s%s: %s",
		UI_CLR_LINE, color, cause, C_RESET, msg
	);
}

void UIServer::PrintStatus(const char* cause, const char* color, Command& cmd) {
	PosnPrintf(
		UI_CMD_STAT_POSN, "%s> %s%s%s: %s %s %s %s",
		UI_CLR_LINE, color, cause, C_RESET,
		cmd.argv[0], cmd.argv[1], cmd.argv[2], cmd.argv[3]
	);
}

void UIServer::DebugLog(const char* fmt, ...) {
	static const unsigned int START = UI_DEBUG_TOP;
	static const unsigned int CAP = UI_DEBUG_CAP;
	static unsigned int line = 0;

	if (line == CAP) {
		for (line = 0; line < CAP; ++line) {
			PosnPrintf(START+line, 6, "%s", UI_CLR_LINE);
		}
		line = 0;
	}
	va_list va;
	va_start(va, fmt);
	io_server().PosnPrintf(START+(line++), 6, fmt, va);
	va_end(va);
}

void UIServer::init() {
	// Clean up initial screen
	Printf("%s%s%s", UI_CLR_SCRN, UI_START_POSN, UI_HIDE_CUR);

	// Set command status scrolling region
	Printf("\033[%d;%dr", UI_SENS_HIST_TOP, UI_SENS_HIST_BOT);

	// Print UI layout
	Printf("═══════════════════════════════════════════════════════════════════════\n\r");
	Printf("%sCS 452 MARKLIN CONTROL%s                  Idle:          |  Time: \n\r", C_PURPLE, C_RESET);
	Printf("═══════════════════════════════════════════════════════════════════════\n\r");
	Printf("\n\r");
	Printf("Train States\n\r");
	Printf("────────────\n\r");
	Printf("train |   "); for (int i = 0; i < NUM_TRAINS; ++i) { Printf("  %d  ", TRAINS[i]); } Printf("\n\r");
	Printf("speed |   \n\r");
	Printf("\n\r");
	Printf("\n\r");
	Printf("Switch Positions\n\r");
	Printf("────────────────\n\r");
	Printf("  1:   2:   3:   4:   5:   6:   7:   8:   9: \n\r");		// switch row 1
	Printf(" 10:  11:  12:  13:  14:  15:  16:  17:  18: \n\r");		// switch row 2
	Printf("\n\r");
	Printf("153:  154:  155:  156: \n\r");								// switch row 3
	Printf("\n\r");
	Printf("Sensors\n\r");
	Printf("───────\n\r");
	Printf("      01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16\n\r");
	Printf(" A | \n\r");			// sensors row 1
	Printf(" B | \n\r");			// sensors row 2
	Printf(" C | \n\r");			// sensors row 3
	Printf(" D | \n\r");			// sensors row 4
	Printf(" E | \n\r");			// sensors row 5
	Printf("\n\r");
	Printf("Recent Sensors Triggered\n\r");
	Printf("────────────────────────\n\r");
	for (int i = UI_SENS_HIST_TOP; i <= UI_SENS_HIST_BOT; ++i) {
		Printf("\n\r");				// sensor history row, including control
	}
	Printf("%s────────────────────────\n\r", UI_SENS_HIST_END);
	Printf("\n\r");
	Printf("\n\r");
	Printf("Command Line Status\n\r");
	Printf("───────────────────\n\r");
	Printf("\n\r");					// command status row
	Printf("───────────────────\n\r");
	Printf("\n\r");
	Printf("───\n\r");
	Printf("PI> \n\r");				// command prompt row
	Printf("───\n\r");
	Printf("\n\r");
	Printf("══════════════════════════════════════════════════════════════════════\n\r");
	Printf("\n\r");
	Printf("Debug Log (Cyclic)\n\r");
	Printf("──────────────────\n\r");
	for (int line = 1; line <= UI_DEBUG_CAP; ++line) {
		char pad = (line < 10) ? ' ' : '\0';
		Printf("%c%d |\n\r", pad, line);
	}
	Printf("──────────────────\n\r");

	// Set cursor to command line start position
	Printf("%s%s", UI_CMD_PMPT_POSN, UI_CLR_LINE);
}
