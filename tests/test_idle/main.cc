#include <lib452.h>


void main() {
	name_server();
	clock_server();
	io_server();

	while (!is_nl(Getc()));
	Reboot();
}