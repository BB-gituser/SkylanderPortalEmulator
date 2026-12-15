#include "pico/rand.h"
#include "pico/stdlib.h"
#include "pico/time.h"

#include "utils/utils.h"

uint32_t cur_time() {
	return to_ms_since_boot(get_absolute_time());
} // get the current time
