#include "debug.h"
#include "syscalls.h"

#define PARENT_DLOG(fmt, ...) DLOG(C_GREEN, "parent", fmt __VA_OPT__(, __VA_ARGS__))
#define CHILD_DLOG(fmt, ...) DLOG(C_YELLOW, "child", fmt __VA_OPT__(, __VA_ARGS__))


// ============================= //
// ===== K1 userspace test ===== //
// ============================= //

void k1_child() {
	int me, parent;
	me = MyTid();
	parent = MyParentTid();
	CHILD_DLOG("--> My ID: %d  |  Parent ID: %d", me, parent);

	Yield();

	me = MyTid();
	parent = MyParentTid();
	CHILD_DLOG("--> My ID: %d  |  Parent ID: %d", me, parent);

	// implicit exit tested here
}

void k1_parent() {
	int child_id;
	PARENT_DLOG("entering...");
	
	// Two lower priority children
	child_id = Create(3, k1_child);
	PARENT_DLOG("Created %d", child_id);

	child_id = Create(3, k1_child);
	PARENT_DLOG("Created %d", child_id);

	// Two higher priority children
	child_id = Create(1, k1_child);
	PARENT_DLOG("Created %d", child_id);

	child_id = Create(0, k1_child);
	PARENT_DLOG("Created %d", child_id);

	// Exit is implicitly done by task wrapper - can invoke explicitly (test here)
	PARENT_DLOG("exiting...");
	Exit();
}


// ======================= //
// ===== Main Driver ===== //
// ======================= //

void main() {
	k1_parent();
}
