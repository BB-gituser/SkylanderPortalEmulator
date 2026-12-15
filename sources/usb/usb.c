#include <stdlib.h>

#include "bsp/board.h"
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "pico/stdlib.h"
#include "tusb.h"

#include "hardware/adc.h"
#include "hardware/gpio.h"
#include "tusb.h"

#include "constants.h"
#include "portal_system/utils.h"
#include "usb/usb.h"
#include "usb/usb_manager.h"
#include "utils/utils.h"
queue *threadQueue;
mutex_t mutex;

void ubsInit() {
	board_init();
	tud_init(0);
}

#define STATUS_PERIOD_MS 10

queue *threadQueue;
mutex_t mutex;

void core1_thread(void) {
	board_init();
	tud_init(0);
	mutex_init(&mutex);
	threadQueue = create_queue(32, sizeof(void *));
	init_send_queue();
	uint32_t next_status = cur_time();

	while (true) {
		tud_task_();

		uint32_t now = cur_time();
		if ((now - next_status) < 0)
			continue;
		next_status = now + STATUS_PERIOD_MS;

		if (mutex_try_enter(&mutex, NULL)) {
			send_queue_item();
			mutex_exit(&mutex);
		}
	}
}