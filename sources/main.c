/*
 // VERSION 2.0
*/

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "ST7735_TFT.h"
#include "hardware/sync.h"
#include "pico/multicore.h"
#include "pico/mutex.h"
#include "pico/rand.h"
#include "pico/stdlib.h"
#include "pico/time.h"

#include "utils/queue.h"

#include "app/app.h"
#include "constants.h"
#include "inputs/joystick.h"
#include "portal_system/slots_manager.h"
#include "sd_card/explorer.h"
#include "sd_card/setup.h"
#include "ui/display.h"
#include "usb/usb.h"
#include "utils/log.h"
#include "utils/system.h"
#include "utils/utils.h"

int main(void) {

	// setup
	init_display();

	FRESULT res = setup_sd_card();
	if (res != FR_OK) {
		char content[1024] = {0};
		snprintf(
			content, 1024,
			"error while setup sd card\nerror code: %d\n\nAuto reboot in 5s",
			res);
		show_info("ERROR mount sd card", content, rgb888_to_rgb565(255, 0, 0));
		sleep_ms(5000);
		reboot();
	}
	res = bmpDraw(SCREEN_W / 2 - 96 / 2, SCREEN_H / 2 - 96 / 2,
				  "0:/pictures/logo.bmp");
	if (res != FR_OK) {
		char content[1024] = {0};
		snprintf(
			content, 1024,
			"error while showing logo\nerror code: %d\n\nAuto reboot in 5s",
			res);
		show_info("ERROR", content, rgb888_to_rgb565(255, 0, 0));
		sleep_ms(5000);
		reboot();
	}
	sleep_ms(2000);

	FILINFO fno;
	if (f_stat("0:/data.bin", &fno) != FR_OK) {
		show_info("INIT APP",
				  "We don't found `data.bin` file.\nwe are going to init "
				  "`data.bin`\nthen it will reboot and be ok",
				  rgb888_to_rgb565(255, 255, 255));
		sleep_ms(2000);

		uint32_t size = 0;
		uint8_t *data = get_dir_as_bin("0:/Skylanders", &size);
		if (!data) {
			show_info("ERROR", "We will reboot in 3 secondes",
					  rgb888_to_rgb565(255, 0, 0));
			sleep_ms(3000);
			reboot();
		}
		FIL fp;
		const char path[] = "0:/data.bin";
		BYTE mode = FA_WRITE | FA_CREATE_ALWAYS;

		res = f_open(&fp, path, mode);

		UINT bw = 0;
		UINT btw = (UINT)size;
		const void *buff = (const void *)data;

		res = f_write(&fp, buff, btw, &bw);
		if (res != FR_OK) {
			// error
		}
		res = f_close(&fp);
		show_info("creation success", "We will reboot in 3 secondes",
				  rgb888_to_rgb565(0, 255, 0));
		sleep_ms(3000);
		reboot();
	}
	FRESULT r = log_init();
	if (r != FR_OK) {
		char content[256] = {0};
		snprintf(content, 256,
				 "error log init\nexit error : %d\nauto reboot in 3s", r);
		show_info("ERROR", content, rgb888_to_rgb565(255, 0, 0));
		sleep_ms(3000);
		reboot();
	}
	show_info("Starting", "[  ] load .bin filelist",
			  rgb888_to_rgb565(255, 255, 255));
	uint32_t nb_items = 0;
	uint8_t err = 0;
	SDItem *SDItemList_ = get_SDItems_list_from_file(&nb_items, &err);
	if (err || !SDItemList_) {
		char content[256] = {0};
		snprintf(content, 256, "exit error : %d\nauto reboot in 3s", err);
		show_info("ERROR", content, rgb888_to_rgb565(255, 0, 0));
		sleep_ms(3000);
		reboot();
	}
	sleep_ms(2000);

	show_info("Starting", "[OK] load .bin filelist\n[  ] Init virtuals Slots",
			  rgb888_to_rgb565(255, 255, 255));
	sleep_ms(1000);
	// init slots
	if (!init_slots()) {
		char content[256] = {0};
		snprintf(content, 256, "fail init slots\nauto reboot in 3s", err);
		show_info("ERROR", content, rgb888_to_rgb565(255, 0, 0));
		sleep_ms(3000);
		reboot();
	}
	show_info("Starting",
			  "[OK] load .bin filelist\n[OK] Init virtuals Slots\n[  ] "
			  "Joystick config",
			  rgb888_to_rgb565(255, 255, 255));
	init_joystick();
	sleep_ms(500);
	show_info("Starting",
			  "[OK] load .bin filelist\n[OK] Init virtuals Slots\n[OK] "
			  "Joystick config\n[  ] start thread",
			  rgb888_to_rgb565(255, 255, 255));

	multicore_launch_core1(core1_thread);

	show_info("Starting",
			  "[OK] load .bin filelist\n[OK] Init virtuals Slots\n[OK] "
			  "Joystick config\n[OK] start thread",
			  rgb888_to_rgb565(255, 255, 255));
	sleep_ms(2000);
	uint32_t lastTime = 0;

	while (true) {
		uint32_t now = cur_time();
		if (lastTime < now) {
			app_task();
			lastTime = now + FPS;
		}
	}
}