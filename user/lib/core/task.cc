#include "syscalls/base.h"
#include "task.h"


void task_start(WorkUnit task_function) {
	task_function();
    Exit();
}

TaskDirectory::TaskDirectory() {
	for (int i = 0; i < NUM_TASKS; ++i) {
		objects[i] = nullptr;
	}
}

TaskDirectory& task_directory() {
	static TaskDirectory tdir;
	return tdir;
}