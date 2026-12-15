#include <stdio.h>
#include <stdlib.h>

#include "constants.h"
#include "ff.h"
#include "portal_system/slots_manager.h"
#include "portal_system/utils.h"
#include "tusb.h"
#include "utils/log.h"
#include "utils/queue.h"
#include "utils/system.h"

queue *send_queue = NULL;

void send_report_size(const uint8_t *report, int size) {
	(void)size;
	enqueue(send_queue, report);
}

void send_report(const uint8_t *report) { send_report_size(report, MSG_SIZE); }

void init_send_queue() { send_queue = create_queue(32, MSG_SIZE); }

void send_queue_item(void) {
	if (is_empty(send_queue)) {
		send_status();
		return;
	}
	if (!tud_hid_ready())
		return;

	uint8_t *item = dequeue(send_queue);
	if (!item)
		return;
	static uint8_t last[MSG_SIZE];
	memcpy(last, item, MSG_SIZE);
	free(item); // plus de fuite
	tud_hid_report(0, last, MSG_SIZE);
}
// doc https://docs.tinyusb.org/en/latest/reference/class/device.html

void tud_mount_cb(void) {}

// Invoked when device is unmounted
void tud_umount_cb(void) {}

void tud_suspend_cb(bool remote_wakeup_en) { (void)remote_wakeup_en; }

void tud_resume_cb(void) {}

void tud_hid_report_complete_cb(uint8_t instance, uint8_t const *report,
								uint16_t len) {
	(void)instance; // usb émmulé (toujours le meme dans notre cas)
	(void)report;
	(void)len; // taille du report
}

uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
							   hid_report_type_t report_type, uint8_t *buffer,
							   uint16_t reqlen) {
	(void)instance;	   // usb émmulé (toujours le meme dans notre cas)
	(void)report_id;   // ID du repport demandé
	(void)report_type; // type de repport demandé
	(void)buffer;	   // output
	(void)reqlen;	   // taille output

	return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
						   hid_report_type_t report_type, uint8_t const *buffer,
						   uint16_t bufsize) {
	(void)instance;	   // usb émmulé (toujours le meme dans notre cas)
	(void)report_id;   // ID du repport demandé
	(void)report_type; // type de repport demandé
	(void)buffer;	   // input
	(void)bufsize;	   // taille input

	uint8_t out[MSG_SIZE];
	if (report_type != HID_REPORT_TYPE_OUTPUT &&
		report_type != HID_REPORT_TYPE_INVALID) {
		return;
	}

	if (bufsize < 1) {
		return;
	}

	char b = *buffer;

	memset(out, 0, sizeof out);

	if (b == 'R') {
		out[0] = 0x52;
		out[1] = 0x02;
		out[2] = 0x1b;
		send_report(out);
	} else if (b == 'J' || b == 'M') { // son ou led pas important
		out[0] = b;
		send_report(out);
	} else if (b == 'A') { // active le portail
		out[0] = 0x41;
		out[1] = (bufsize > 1) ? buffer[1] : 0;
		out[2] = 0xff;
		out[3] = 0x77;
		send_report(out);
		if (bufsize > 1 && buffer[1] == 0x01) {
			// shutthefuckup = false;
		}
	} else if (b == 'S') { // etats des figurines
		send_status();
	} else if (b == 'Q') { // lire block de 16 octets
		if (bufsize < 3) {
			return;
		}
		add_log("\nQ : ");
		uint8_t index = buffer[1] & 0x0F;
		char msg[256] = {0};
		if (index >= MAX_SKYLANDER_COUNT) {
			snprintf(msg, 255, "- error index %d", index);
			add_log(msg);
			return;
		}
		snprintf(msg, 255, "- valid index: %d", index);
		add_log(msg);
		Slot *s = ((slotsList->slots) + index);
		FIL *f = s->file;
		if (!f) {
			snprintf(msg, 255, "- error file is NULL");
			add_log(msg);
			return;
		}
		out[0] = 0x51;
		out[2] = buffer[2];

		out[1] = 0x10 | index;


		FRESULT fr = f_lseek(f, buffer[2] * BLOCK_SIZE);
		if (fr != FR_OK) {
			snprintf(msg, 255, "- error f_lseek return: %d", fr);
			add_log(msg);

			return;
		}

		UINT actual_len = 0;
		fr = f_read(f, out + 3, BLOCK_SIZE, &actual_len);

		if (fr != FR_OK || actual_len != BLOCK_SIZE) {
			snprintf(msg, 255, "- error read return: %d", fr);
			add_log(msg);
			// error
			return;
		}
		send_report(out);
		snprintf(msg, 255, "- success send : [%s]", out);
		add_log(msg);
	} else if (b == 'W') {

		if (bufsize < 3 + BLOCK_SIZE) {
			return;
		}
		Slot *s = get_slot_from_index(buffer[1] & 0x0F);
		if (s == NULL) {
			return;
		}
		FIL *f = s->file;
		if (!f) {
			return;
		}

		UINT actual_len = 0;
		f_lseek(f, buffer[2] * BLOCK_SIZE); // positionner AVANT d'ecrire
		FRESULT fr = f_write(f, buffer + 3, BLOCK_SIZE, &actual_len);
		f_sync(f); // sinon la modif reste en cache et n'arrive pas sur la SD
		if (fr != FR_OK || actual_len != BLOCK_SIZE) {
			// printf("Write: fr=%d len=%u (attendu %u)\n", (int)fr,
			//(unsigned)actual_len, (unsigned)BLOCK_SIZE);
			// error
			return;
		}

		// reponse = echo de la requete (comme avant), avec l'index corrige
		memcpy(out, buffer, 3 + BLOCK_SIZE);
		out[1] = 0x10 | (buffer[1] & 0x0F);
		send_report(out);

	} else if (b == 'c') {
		uint16_t n = bufsize < MSG_SIZE ? bufsize : MSG_SIZE;
		memcpy(out, buffer, n);
		send_report(out);
	}

	return;
}

void tud_task_() { tud_task(); }