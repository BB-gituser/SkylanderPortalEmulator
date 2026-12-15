#include "portal_system/utils.h"
#include "portal_system/slots_manager.h"

#include "ff.h"
#include "pico/time.h"
#include <stddef.h>

#include "usb/usb_manager.h"

int sense_counter = 0;

FRESULT read_skylander_bin(FIL *fil, SkylanderDump *dump) {
	UINT bytesRead;
	FRESULT res = f_read(fil, dump->raw_data, SKYLANDER_FILE_SIZE, &bytesRead);

	if (res != FR_OK || bytesRead != SKYLANDER_FILE_SIZE) {
		return (res == FR_OK) ? FR_INT_ERR : res;
	}

	dump->uid = (uint32_t)dump->raw_data[0] |
				((uint32_t)dump->raw_data[1] << 8) |
				((uint32_t)dump->raw_data[2] << 16) |
				((uint32_t)dump->raw_data[3] << 24);

	uint8_t *block1 = &dump->raw_data[16];
	dump->character_id = (uint16_t)block1[0] | ((uint16_t)block1[1] << 8);

	dump->variant_id = (uint16_t)block1[12] | ((uint16_t)block1[13] << 8);

	return FR_OK;
}

void send_status() {
	uint8_t out[MSG_SIZE];
	create_status(out);
	send_report(out);
}

int get_nloaded_slots() {
	int len = MAX_SKYLANDER_COUNT;

	int out = 0;
	for (int i = 0; i < len; i++) {
		Slot *s = get_slot_from_index(i);
		if (s->statut != EMPTY)
			out++;
	}
	return out;
}

int get_loaded_slot_from_index_loaded(int index) {
	if (index < 0)
		return -1;
	int len = MAX_SKYLANDER_COUNT;

	for (int i = 0; i < len; i++) {
		Slot *s = get_slot_from_index(i);
		if (s->statut == PRESENT) {
			if (index == 0)
				return i;
			index--;
		}
	}
	return -1; // out
}

int file_is_used_by_index(int fileIndex) {
	int len = MAX_SKYLANDER_COUNT;

	for (int i = 0; i < len; i++) {
		Slot *s = get_slot_from_index(i);
		if ((s->fileID == fileIndex) && (s->statut != EMPTY)) {
			return 1;
		}
	}
	return 0;
}

void create_status(uint8_t out[MSG_SIZE]) {
	for (int i = 0; i < MSG_SIZE; i++)
		out[i] = 0x00;
	out[0] = 0x53;
	uint32_t m = calculate_sens_bitmask();
	out[1] = m & 0xFF;
	out[2] = (m >> 8) & 0xFF;
	out[3] = (m >> 16) & 0xFF;
	out[4] = (m >> 24) & 0xFF;
	out[5] = sense_counter++;
	out[6] = 0x01;
}

uint32_t calculate_sens_bitmask(void) {
	uint32_t mask = 0;
	Slot *slots_list = slotsList->slots;
	for (int i = 0; i < MAX_SKYLANDER_COUNT; i++) {
		uint32_t bits;
		switch (slots_list[i].statut) {
		case PRESENT:
			bits = 0x1;
			break;
		case JUST_REMOVED:
			bits = 0x2;
			slots_list[i].statut = EMPTY;
			break;
		case JUST_ADDED:
			bits = 0x3;
			slots_list[i].statut = PRESENT;
			break;
		case EMPTY:
		default:
			bits = 0x0;
			break;
		}
		mask |= bits << (2 * i);
	}
	return mask;
}
