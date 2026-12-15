#include "utils/system.h"

void reboot() {
	watchdog_reboot(0, 0, 0);
	while (true) {
		tight_loop_contents();
	}
}