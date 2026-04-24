#include "terminal.h"
#include "ui.h"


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
		Printf(
			"%s%s%s%u%%%s%s",
			UI_SET_JMP, UI_IDLE_POSN,
			colo, idle_percent, C_RESET,
			UI_LNG_JMP
		);
	}
	void print_time() {
		Printf(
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
			TrackMeta& track = *msg.track;

			for (int i = 0; i < NUM_TRAINS; ++i) {
				step = track.get_tr_step(TRAINS[i]);
				color = (step == 0) ? C_WHITE : (step < 6) ? C_YELLOW
					  : (step < 11) ? C_GREEN : C_RED;
				Printf(
					"%s\033[%u;%uH%c%s%u%s%s",
					UI_SET_JMP,
					row, col_start + i*4,
					(step < 10) ? ' ' : '\0',
					color, step, C_RESET,
					UI_LNG_JMP
				);
			}
			track.tr_reset();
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
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& track = *msg.track;
			Printf(
				"%s%s%s  1:%c  2:%c  3:%c  4:%c  5:%c  6:%c   7:%c   8:%c   9:%c%s",
				UI_SET_JMP, UI_SW_TB_POSN[0], UI_CLR_LINE,
				track.get_sw_posn(1), track.get_sw_posn(2), track.get_sw_posn(3),
				track.get_sw_posn(4), track.get_sw_posn(5), track.get_sw_posn(6),
				track.get_sw_posn(7), track.get_sw_posn(8), track.get_sw_posn(9),
				UI_LNG_JMP
			);
			Printf(
				"%s%s%s 10:%c 11:%c 12:%c 13:%c 14:%c 15:%c  16:%c  17:%c  18:%c%s",
				UI_SET_JMP, UI_SW_TB_POSN[1], UI_CLR_LINE,
				track.get_sw_posn(10), track.get_sw_posn(11), track.get_sw_posn(12),
				track.get_sw_posn(13), track.get_sw_posn(14), track.get_sw_posn(15),
				track.get_sw_posn(16), track.get_sw_posn(17), track.get_sw_posn(18),
				UI_LNG_JMP
			);
			Printf(
				"%s%s%s153:%c 154:%c    155:%c 156:%c%s",
				UI_SET_JMP, UI_SW_TB_POSN[2], UI_CLR_LINE,
				track.get_sw_posn(SW_0_0), track.get_sw_posn(SW_0_1),
				track.get_sw_posn(SW_1_0), track.get_sw_posn(SW_1_1),
				UI_LNG_JMP
			);
			track.sw_reset();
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
	const char* sens(sens_bank_t bank, uint16_t id) {
		sens_val_t val = msg.track->get_sens(bank, id);
		return (val == SENS_ON) ? "\033[33mX\033[0m" : ".";
	}
	void main() {
		const int server_tid = MyParentTid();
		for (;;) {
			Send<UIMessage,UIMessage>(server_tid, msg, msg, message_t::UI_SERVER);
			TrackMeta& track = *msg.track;
			
			// Print sensor table
			for (char ch_bank = BANK_A; ch_bank <= BANK_E; ++ch_bank) {
				sens_bank_t bank = static_cast<sens_bank_t>(ch_bank);
				Printf(
					"%s%s%s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s  %s%s",
					UI_SET_JMP, UI_SENS_TB_POSN[ch_bank-BANK_A], UI_CLR_LINE,
					sens(bank, 1), sens(bank, 2), sens(bank, 3), sens(bank, 4),
					sens(bank, 5), sens(bank, 6), sens(bank, 7), sens(bank, 8),
					sens(bank, 9), sens(bank, 10), sens(bank, 11), sens(bank, 12),
					sens(bank, 13), sens(bank, 14), sens(bank, 15), sens(bank, 16),
					UI_LNG_JMP
				);
			}
			track.sens_reset();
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
	if (msg.track == nullptr) { return; }
	if (courier_tid < 0) { courier_tid = stid; }
	rp = msg;

	// dismiss each worker as feasible
	static bool sensor_first = true;
	if (train_ready && msg.track->tr_modified()) {
		train_ready = false;
		rp.id = uicall_t::Train;
		reply(worker_train->Tid());
	}
	if (turnout_ready && msg.track->sw_modified()) {
		turnout_ready = false;
		rp.id = uicall_t::Turnout;
		reply(worker_turnout->Tid());
	}
	if (sensor_ready && (sensor_first || msg.track->sens_modified())) {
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

UIMessage::UIMessage(uicall_t id, TrackMeta* track) : id(id), track(track) {}


// =============================== //
// ===== UI Server Interface ===== //
// =============================== //

void UIServer::Data(UIMessage& req) {
	Send<UIMessage,UIMessage>(Tid(), req, req, message_t::UI_SERVER);
}

void UIServer::PrintStatus() {
	Printf(
		"%s%s>\n\r%s",
		UI_SET_JMP, UI_CMD_STAT_POSN, UI_LNG_JMP
	);
}

void UIServer::PrintStatus(const char* cause, const char* color, const char* msg) {
	Printf(
		"%s%s> %s%s%s: %s\n\r%s",
		UI_SET_JMP, UI_CMD_STAT_POSN,
		color, cause, C_RESET, msg,
		UI_LNG_JMP
	);
}

void UIServer::PrintStatus(const char* cause, const char* color, Command& cmd) {
	Printf(
		"%s%s> %s%s%s: %s %s %s %s\n\r%s",
		UI_SET_JMP, UI_CMD_STAT_POSN,
		color, cause, C_RESET, 
		cmd.argv[0], cmd.argv[1], cmd.argv[2], cmd.argv[3],
		UI_LNG_JMP
	);
}

void UIServer::DebugLog(int num, const char* msg) {
	static unsigned int CAP = 10;
	static unsigned int line = 0;

	if (line == CAP) {
		for (line = 0; line < CAP; ++line) {
			Printf(
				"%s\033[%u;1H%s%s",
				UI_SET_JMP, UI_DEBUG_TOP + line, UI_CLR_LINE, UI_LNG_JMP
			);
		}
		line = 0;
	}
	Printf(
		"%s\033[%u;1H%d | %s%s",
		UI_SET_JMP, UI_DEBUG_TOP + line++, num, msg, UI_LNG_JMP
	);
}

void UIServer::init() {
	// Clean up initial screen
	Printf("%s%s%s", UI_CLR_SCRN, UI_START_POSN, UI_HIDE_CUR);

	// Set command status scrolling region
	Printf("\033[%d;%dr", UI_CMD_STAT_TOP, UI_CMD_STAT_BOT);

	// Print UI layout
	Printf("═══════════════════════════════════════════════════════════════════════\n\r");
	Printf("%sCS 452 MARKLIN CONTROL%s                     Idle:       |  Time: \n\r", C_PURPLE, C_RESET);
	Printf("═══════════════════════════════════════════════════════════════════════\n\r");
	Printf("\n\r");
	Printf("Train States\n\r");
	Printf("────────────\n\r");
	Printf("train |   13  14  15  17  18  55\n\r");
	Printf("speed |   \n\r");
	Printf("\n\r");
	Printf("\n\r");
	Printf("Switch Positions\n\r");
	Printf("────────────────\n\r");
	Printf("\n\r");					// switch row 1
	Printf("\n\r");					// switch row 2
	Printf("\n\r");
	Printf("\n\r");					// switch row 3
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
	Printf("\n\r");
	Printf("Command Line Status\n\r");
	Printf("───────────────────\n\r");
	Printf("\n\r");					// command status row 1
	Printf("\n\r");					// command status row 2
	Printf("\n\r");					// command status row 3
	Printf("\n\r");					// command status row 4
	Printf("\n\r");					// command status row 5
	Printf("\n\r");					// command status row 6 (control)
	Printf("%s───────────────────\n\r", UI_CMD_STAT_END);
	Printf("\n\r");
	Printf("───\n\r");
	Printf("PI> \n\r");				// command prompt row
	Printf("───\n\r");
	Printf("\n\r");
	Printf("══════════════════════════════════════════════════════════════════════\n\r");

	// Set cursor to command line start position
	Printf("%s%s", UI_CMD_PMPT_POSN, UI_CLR_LINE);
}
