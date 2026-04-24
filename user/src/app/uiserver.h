#pragma once

#include <lib452.h>

// Forward declaration
struct Command;
class UIServer;

class UITrain;
class UITurnout;
class UISensor;


// ===================== //
// === UI ANSI Chars === //
// ===================== //

// Cursor positions for selective updates
constexpr const char* UI_START_POSN    = "\033[H";
constexpr const char* UI_IDLE_POSN     = "\033[2;47H";
constexpr const char* UI_CLOCK_POSN    = "\033[2;65H";
constexpr const char* UI_TRAIN_POSN    = "\033[8;11H";
constexpr const char* UI_SW_TB_POSN[3] = {
	"\033[13;1H",
	"\033[14;1H",
	"\033[16;1H"
};
constexpr const int UI_SW_TB_ROW[3] = { 13, 14, 16 };
constexpr const char* UI_SENS_TB_POSN[NUM_SENS_BNK] = {
	"\033[21;6H",
	"\033[22;6H",
	"\033[23;6H",
	"\033[24;6H",
	"\033[25;6H"
};
constexpr const int UI_SENS_TB_ROW_INIT = 21;
constexpr const int UI_SENS_TB_COL_INIT = 6;
constexpr const int UI_SENS_HIST_TOP    = 29;
constexpr const int UI_SENS_HIST_BOT    = 36;
constexpr const char* UI_SENS_HIST_POSN = "\033[36;1H";				// +0
constexpr const char* UI_SENS_HIST_END  = "\033[37;1H";				// +1
constexpr const char* UI_CMD_STAT_POSN  = "\033[42;1H";				// +6
constexpr const char* UI_CMD_PMPT_POSN  = "\033[46;5H";				// +10
constexpr const int UI_DEBUG_TOP        = UI_SENS_HIST_BOT + 17;	// +17
constexpr const int UI_DEBUG_CAP        = 10;

// Special ANSI char constants
constexpr const char* UI_SET_JMP  = "\033[s";
constexpr const char* UI_LNG_JMP  = "\033[u";

constexpr const char* UI_CLR_SCRN = "\033[2J";
constexpr const char* UI_CLR_LINE = "\033[K";
constexpr const char* UI_HIDE_CUR = "\033[?25l";

constexpr const char* UI_SENS_ON  = "⏽";
constexpr const char* UI_SENS_OFF = "⭘";


// ====================== //
// === UI Server Data === //
// ====================== //

enum class uicall_t {
	Data,		// incoming data from courier
	Train,		// train ui worker
	Turnout,	// turnout/swtich ui worker
	Sensor,		// sensor ui worker
};

typedef enum uicall_error_t {
	UICALL_OK     = 0,
	UICALL_NOT_OK = -1,
} uicall_error_t;

// Requisition type (* -> marklin server)
// Vary reply type, client/courier responsible for type matching
struct UIMessage {
	uicall_t id;
	TrackMeta* meta;
  public:
	UIMessage(UIMessage&) = default;
	UIMessage(uicall_t id=uicall_t::Data, TrackMeta* meta=nullptr);
};


// ================= //
// === UI Server === //
// ================= //

// global instance
constexpr const char UI_SERVER_NAME[] = "ui server";
UIServer& ui_server();

server(UIServer,
	// update logic
	bool train_ready, turnout_ready, sensor_ready;

	// UI workers
	UITrain* worker_train;
	UITurnout* worker_turnout;
	UISensor* worker_sensor;

	// UI courier
	int courier_tid;

	// message passing
	UIMessage msg, rp;
	int stid;
	
  private:
	void receive();
	void process();
	void reply(int rtid);

	void uicall_Data();
	void init();
	friend UIServer& ui_server();

  public:
	UIServer();

	// courier mailbox
	void Data(UIMessage& req);

	// general purpose printing in UI
	void PrintStatus();
	void PrintStatus(const char* cause, const char* color, const char* msg);
	void PrintStatus(const char* cause, const char* color, Command& cmd);
	void DebugLog(const char* fmt, ...);

	// NOTE: feed mouse clicks
	// void MouseClick(const char* code);
);
