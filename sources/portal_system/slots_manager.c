#include "portal_system/slots_manager.h"
#include "db/db_skylanders.h"
#include "portal_system/utils.h"
#include "sd_card/explorer.h"
#include "usb/usb.h"

SlotsList *slotsList = NULL;

SlotsList *init_slots() {
	slotsList = calloc(1, sizeof(SlotsList));
	if (!slotsList) {
		slotsList = NULL;
		return NULL;
	}
	Slot *slots = calloc(MAX_SKYLANDER_COUNT, sizeof(Slot));
	if (!slots) {
		free(slotsList);
		slotsList = NULL;
		return NULL;
	}
	for (int i = 0; i < MAX_SKYLANDER_COUNT; i++) {
		(slots + i)->fileID = -1;
		(slots + i)->statut = EMPTY;
		(slots + i)->file = NULL;
		(slots + i)->skylander = NULL;
	}
	slotsList->slots = slots;
	slotsList->head = 0;
	return slotsList;
}

Slot *get_slot_from_index(int index) {
	if (MAX_SKYLANDER_COUNT <= index)
		return NULL;
	return (slotsList->slots + index);
}

void unload_slot(int index) {
	Slot *slot = get_slot_from_index(index);
	if (!slot || !(slot->file))
		return;
	f_close(slot->file);
	free(slot->file);
	slot->file = NULL;
	free(slot->skylander);
	slot->skylander = NULL;
	slot->statut = JUST_REMOVED;
}

int load_slot(int *slotIndex, int fileIndex) {
	/*
	 * update slotIndex
	 *
	 * return FR_OK on success
	 * return ..... on error
	 */

	*slotIndex = get_index_of_file(fileIndex);
	Slot *slots = slotsList->slots;
	if (*slotIndex == -1) {
		int temp = (slotsList->head) == 0 ? 15 : (slotsList->head) - 1;
		if ((((slots + (slotsList->head))->statut) != EMPTY) &&
			(temp != (slotsList->head))) {
			(slotsList->head) = ((slotsList->head) + 1) % MAX_SKYLANDER_COUNT;
		}

		if (((slots + (slotsList->head))->statut) != EMPTY) {
			return -4;
		}
		*slotIndex = (slotsList->head);
	}

	Slot *currentSlot = (slots + (*slotIndex));

	char *path = get_path(fileIndex);

	FIL *file = malloc(sizeof(FIL));
	if (!file) {
		return -2;
	}

	FRESULT fr = f_open(file, path, FA_READ | FA_WRITE);
	free(path);
	if (fr != FR_OK) {
		free(file);
		return fr;
	}

	SkylanderDump dump;
	fr = read_skylander_bin(file, &dump);
	if (fr != FR_OK) {
		f_close(file);
		free(file);
		return fr;
	}
	skylander_db_item *fig_data = get_skylander_item_from_id_variantId(
		dump.character_id, dump.variant_id);
	if (!fig_data) {
		f_close(file);
		free(file);
		return -1;
	}
	mutex_try_enter(&mutex, NULL);

	currentSlot->skylander = malloc(sizeof(skylander_db_item));
	if (!(currentSlot->skylander)) {
		f_close(file);
		free(file);
		return -3;
	}
	currentSlot->skylander = fig_data;

	currentSlot->file = file;
	currentSlot->statut = JUST_ADDED;

	currentSlot->fileID = fileIndex;
	mutex_exit(&mutex);
	return FR_OK;
}

int get_index_of_file(int fileIndex) {
	Slot *slots = slotsList->slots;
	for (int i = 0; i < MAX_SKYLANDER_COUNT; i++) {
		if ((slots + i)->fileID == fileIndex) {
			return i;
		}
	}
	return -1;
}