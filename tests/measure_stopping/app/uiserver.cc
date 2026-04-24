#include "uiserver.h"

#define MASK_UI(fmt, ...)


// =============================== //
// ===== Timing Display Task ===== //
// =============================== //

// completely asynchronous
task(UITiming,
	int idle_percent;
	int ticks;
	int tenths, seconds, minutes;
	char pad_minutes, pad_seconds;

	// helper print methods
	void print_idle() {
		// check if same, update otherwise
		int percent = IdleTime();
		if (percent == idle_percent) { return; }
		idle_percent = percent;

		// reprint idle time
		const char* colo = (idle_percent < 50) ? C_RED   : (idle_percent < 90) ? C_YELLOW
						 : (idle_percent < 99) ? C_GREEN : C_PURPLE;
		MASK_UI(
			"%s%s%s%u%%%s%s",
			UI_SET_JMP, UI_IDLE_POSN,
			colo, idle_percent, C_RESET,
			UI_LNG_JMP
		);
	}
	void print_time() {
		MASK_UI(
			"%s%s%s%s%c%d:%c%d.%d%s%s",
			UI_SET_JMP, UI_CLOCK_POSN, UI_CLR_LINE, 
			C_CYAN,
			pad_minutes, minutes,
			pad_seconds, seconds,
			tenths,
			C_RESET,
			UI_LNG_JMP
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
	UITiming() : idle_percent(-1), ticks(Time()) {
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
		const char* color;
		int step;
		const int col_start = 11, row = 8;
		const int server_tid = MyParentTid();
		UIMessage msg = {uicall_t::Train};

		for (;;) {
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& meta = *msg.meta;

			// TODO: convert to PosnPrintf
			for (int i = 0; i < NUM_TRAINS; ++i) {
				step = meta.get_tr_step(TRAINS[i]);
				color = (step == 0) ? C_WHITE : (step < 6) ? C_YELLOW
					  : (step < 11) ? C_GREEN : C_RED;
				MASK_UI(
					"%s\033[%u;%uH%c%s%u%s%s",
					UI_SET_JMP,
					row, col_start + i*4,
					(step < 10) ? ' ' : '\0',
					color, step, C_RESET,
					UI_LNG_JMP
				);
			}
			meta.tr_reset();
		}
	}
  public:
	UITrain() {}
); // UITrain


// ======================================= //
// ===== Switch/Turnout Display Task ===== //
// ======================================= //

task(UITurnout,
	void main() {
		const int server_tid = MyParentTid();
		UIMessage msg = {uicall_t::Turnout};
		for (;;) {
			// TODO: convert to PosnPrintf
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& meta = *msg.meta;
			MASK_UI(
				"%s%s%s  1:%c  2:%c  3:%c  4:%c  5:%c  6:%c   7:%c   8:%c   9:%c%s",
				UI_SET_JMP, UI_SW_TB_POSN[0], UI_CLR_LINE,
				meta.get_sw_posn(1), meta.get_sw_posn(2), meta.get_sw_posn(3),
				meta.get_sw_posn(4), meta.get_sw_posn(5), meta.get_sw_posn(6),
				meta.get_sw_posn(7), meta.get_sw_posn(8), meta.get_sw_posn(9),
				UI_LNG_JMP
			);
			MASK_UI(
				"%s%s%s 10:%c 11:%c 12:%c 13:%c 14:%c 15:%c  16:%c  17:%c  18:%c%s",
				UI_SET_JMP, UI_SW_TB_POSN[1], UI_CLR_LINE,
				meta.get_sw_posn(10), meta.get_sw_posn(11), meta.get_sw_posn(12),
				meta.get_sw_posn(13), meta.get_sw_posn(14), meta.get_sw_posn(15),
				meta.get_sw_posn(16), meta.get_sw_posn(17), meta.get_sw_posn(18),
				UI_LNG_JMP
			);
			MASK_UI(
				"%s%s%s153:%c 154:%c    155:%c 156:%c%s",
				UI_SET_JMP, UI_SW_TB_POSN[2], UI_CLR_LINE,
				meta.get_sw_posn(SW_0_0), meta.get_sw_posn(SW_0_1),
				meta.get_sw_posn(SW_1_0), meta.get_sw_posn(SW_1_1),
				UI_LNG_JMP
			);
			meta.sw_reset();
		}
	}
  public:
	UITurnout() {}
); // UITurnout


// ================================ //
// ===== Sensors Display Task ===== //
// ================================ //

task(UISensor,
	UIMessage msg;
	sens_t sensbuf[TrackMeta::CAP];
	int timesbuf[TrackMeta::CAP];

	const char* sens(sens_bank_t bank, uint16_t id) {
		sens_val_t val = msg.meta->get_sens(bank, id);
		return (val == SENS_ON) ? "\033[33mX\033[0m" : ".";
	}
	
	void main() {
		const int server_tid = MyParentTid();
		for (;;) {
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& meta = *msg.meta;
			
			// TODO: convert to PosnPrintf
			// Print sensor table
			for (char ch_bank = BANK_A; ch_bank <= BANK_E; ++ch_bank) {
				sens_bank_t bank = static_cast<sens_bank_t>(ch_bank);
				MASK_UI(
					"%s%s%s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s%s",
					UI_SET_JMP, UI_SENS_TB_POSN[ch_bank-BANK_A], UI_CLR_LINE,
					sens(bank, 1), sens(bank, 2), sens(bank, 3), sens(bank, 4),
					sens(bank, 5), sens(bank, 6), sens(bank, 7), sens(bank, 8),
					sens(bank, 9), sens(bank, 10), sens(bank, 11), sens(bank, 12),
					sens(bank, 13), sens(bank, 14), sens(bank, 15), sens(bank, 16),
					UI_LNG_JMP
				);
			}
			
			// Flush sensor history buffer
			int count = meta.get_sens_hist(sensbuf, timesbuf);
			for (int i = 0; i < count; ++i) {
				const char* color = (sensbuf[i].state == SENS_ON) ? C_GREEN : C_RED;
				const char* symbol = (sensbuf[i].state == SENS_ON) ? UI_SENS_ON : UI_SENS_OFF;
				MASK_UI(
					UI_SENS_HIST_POSN, "[%d] %c%u %s%s%s\n\r",
					timesbuf[i], sensbuf[i].bank, sensbuf[i].number,
					color, symbol, C_RESET
				);
			}
			meta.sens_reset();
		}
	}
  public:
	UISensor() : msg(uicall_t::Sensor) {}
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
	MASK_UI(UI_CMD_STAT_POSN, "%s>", UI_CLR_LINE);
}

void UIServer::PrintStatus(const char* cause, const char* color, const char* msg) {
	MASK_UI(
		UI_CMD_STAT_POSN, "%s> %s%s%s: %s",
		UI_CLR_LINE, color, cause, C_RESET, msg
	);
}

void UIServer::PrintStatus(const char* cause, const char* color, Command& cmd) {
	MASK_UI(
		UI_CMD_STAT_POSN, "%s> %s%s%s: %s %s %s %s",
		UI_CLR_LINE, color, cause, C_RESET,
		cmd.argv[0], cmd.argv[1], cmd.argv[2], cmd.argv[3]
	);
}

void UIServer::DebugLog(const char* fmt, ...) {
	static const unsigned int START = UI_DEBUG_TOP;
	static const unsigned int CAP = UI_DEBUG_CAP;
	static unsigned int line = 0;

	if (line == CAP) { line = 0; }
	va_list va;
	va_start(va, fmt);
	MASK_UI(START+(line++), 6, fmt, va);
	io_server().VPrintf(fmt, va);
	va_end(va);
}

void UIServer::init() {
	// Clean up initial screen
	MASK_UI("%s%s%s", UI_CLR_SCRN, UI_START_POSN, UI_HIDE_CUR);

	// Set command status scrolling region
	MASK_UI("\033[%d;%dr", UI_SENS_HIST_TOP, UI_SENS_HIST_BOT);

	// Print UI layout
	MASK_UI("═══════════════════════════════════════════════════════════════════════\n\r");
	MASK_UI("%sCS 452 MARKLIN CONTROL%s                     Idle:       |  Time: \n\r", C_PURPLE, C_RESET);
	MASK_UI("═══════════════════════════════════════════════════════════════════════\n\r");
	MASK_UI("\n\r");
	MASK_UI("Train States\n\r");
	MASK_UI("────────────\n\r");
	MASK_UI("train |   "); for (int i = 0; i < NUM_TRAINS; ++i) { MASK_UI("%d  ", TRAINS[i]); } MASK_UI("\n\r");
	MASK_UI("speed |   \n\r");
	MASK_UI("\n\r");
	MASK_UI("\n\r");
	MASK_UI("Switch Positions\n\r");
	MASK_UI("────────────────\n\r");
	MASK_UI("\n\r");					// switch row 1
	MASK_UI("\n\r");					// switch row 2
	MASK_UI("\n\r");
	MASK_UI("\n\r");					// switch row 3
	MASK_UI("\n\r");
	MASK_UI("Sensors\n\r");
	MASK_UI("───────\n\r");
	MASK_UI("      01 02 03 04 05 06 07 08 09 10 11 12 13 14 15 16\n\r");
	MASK_UI(" A | \n\r");			// sensors row 1
	MASK_UI(" B | \n\r");			// sensors row 2
	MASK_UI(" C | \n\r");			// sensors row 3
	MASK_UI(" D | \n\r");			// sensors row 4
	MASK_UI(" E | \n\r");			// sensors row 5
	MASK_UI("\n\r");
	MASK_UI("Recent Sensors Triggered\n\r");
	MASK_UI("────────────────────────\n\r");
	for (int i = UI_SENS_HIST_TOP; i <= UI_SENS_HIST_BOT; ++i) {
		MASK_UI("\n\r");				// sensor history row, including control
	}
	MASK_UI("%s────────────────────────\n\r", UI_SENS_HIST_END);
	MASK_UI("\n\r");
	MASK_UI("\n\r");
	MASK_UI("Command Line Status\n\r");
	MASK_UI("───────────────────\n\r");
	MASK_UI("\n\r");					// command status row
	MASK_UI("───────────────────\n\r");
	MASK_UI("\n\r");
	MASK_UI("───\n\r");
	MASK_UI("PI> \n\r");				// command prompt row
	MASK_UI("───\n\r");
	MASK_UI("\n\r");
	MASK_UI("══════════════════════════════════════════════════════════════════════\n\r");
	MASK_UI("\n\r");
	MASK_UI("\n\r");
	MASK_UI("Debug Log (Cyclic)\n\r");
	MASK_UI("──────────────────\n\r");
	for (int line = 1; line <= UI_DEBUG_CAP; ++line) {
		char pad = (line < 10) ? ' ' : '\0';
		MASK_UI("%c%d |\n\r", pad, line);
	}
	MASK_UI("──────────────────\n\r");

	// Set cursor to command line start position
	MASK_UI("%s%s", UI_CMD_PMPT_POSN, UI_CLR_LINE);
}
