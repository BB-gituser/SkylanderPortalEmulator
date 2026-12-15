#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ff.h"

#include "sd_card/explorer.h"

#include "ui/display.h"
#include "utils/queue.h"

SDItem *SDItemList = NULL;

FRESULT count_item_in_dir(const char *dirPath, uint32_t *count) {
	DIR dir;
	FILINFO info;
	FRESULT res = f_opendir(&dir, dirPath);

	if (res != FR_OK)
		return res;

	while (res == FR_OK) {
		res = f_readdir(&dir, &info);

		if (res != FR_OK || info.fname[0] == '\0')
			break;

		if (info.fname[0] == '.')
			continue; // folder . or ..

		(*count)++;

		if (info.fattrib & AM_DIR) { // si dossier
			char folderPath[512];
			snprintf(folderPath, sizeof(folderPath), "%s/%s", dirPath,
					 info.fname);
			res = count_item_in_dir(folderPath, count);
			if (res != FR_OK)
				break;
		}
	}

	f_closedir(&dir);
	return res;
}

/*
	format :
4	XX XX XX XX
	version
4	XX XX XX XX
	nb_items

	item:
	4	XX XX XX XX
		id
	4	XX XX XX XX
		parent id
	53	XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX
XX XX XX XX XX XX XX XX name 1 	XX type (0x01 : file, 0x10 : folder) 2	XX XX
		data (bitwise au cas ou)

		total 64 bytes


total 8 + 64 * nb_items
*/

typedef struct item_queue {
	uint32_t Parentid;
	char *path;
} item_queue;

uint8_t *get_dir_as_bin(const char *dirPath, uint32_t *size) {
	*size = 0;
	uint32_t count_items = 1;
	FRESULT res = count_item_in_dir(dirPath, &count_items);
	if (res != FR_OK)
		return NULL;
	uint8_t *datas = calloc(8 + ITEM_SIZE * count_items, sizeof(uint8_t));
	if (!datas)
		return NULL;

	uint32_t version = SERIAL_VERSION;
	memcpy(datas, (uint8_t *)(&version), sizeof(uint32_t));
	memcpy(datas + 4, (uint8_t *)(&count_items), sizeof(uint32_t));

	uint32_t id = 0;

	// parcours largeur
	queue *queue = create_queue(count_items, sizeof(item_queue));
	item_queue base = {.Parentid = -1, .path = strdup(dirPath)};
	enqueue(queue, &base);
	uint32_t index = 8;
	ProgressBar pb = initProgressBar(
		SCREEN_W / 2 - 120 / 2, SCREEN_H * 3 / 4, 120, 8, (int)count_items,
		rgb888_to_rgb565(127, 127, 127), rgb888_to_rgb565(0, 255, 0));
	while (!is_empty(queue)) {
		item_queue *item = dequeue(queue);
		char *path = item->path;
		uint32_t parentID = item->Parentid;

		DIR dir;
		FILINFO info;

		FRESULT r = f_stat(path, &info);
		if (r != FR_OK)
			return NULL;

		memcpy(datas + index, &id, sizeof(uint32_t));
		index += 4;
		memcpy(datas + index, &parentID, sizeof(uint32_t));
		index += 4;

		char name[NAME_MAX_LEN] = {0};
		strcpy(name, info.fname);
		memcpy(datas + index, (void *)name, sizeof(char) * NAME_MAX_LEN);

		index += NAME_MAX_LEN;

		if (info.fattrib & AM_DIR)
			datas[index] = 0x10;
		else
			datas[index] = 0x01;

		index++;

		datas[index] = 0;

		index++;

		datas[index] = 0;

		index++;

		if (info.fattrib & AM_DIR) {
			res = f_opendir(&dir, path);
			while (res == FR_OK) {
				res = f_readdir(&dir, &info);

				if (res != FR_OK || info.fname[0] == '\0')
					break;

				if (info.fname[0] == '.')
					continue; // folder . or ..

				char new_path[512];
				snprintf(new_path, sizeof(new_path), "%s/%s", path, info.fname);
				item_queue next = {.Parentid = id, .path = strdup(new_path)};
				enqueue(queue, &next);
			}
			f_closedir(&dir);
			res = FR_OK;
		}
		updateProgressBar(&pb, id);
		drawProgressBar(pb);
		id++;

		free(path);
		free(item);
	}

	*size = (8 + ITEM_SIZE * count_items);
	free(queue);
	return datas;
}

static uint32_t read_u32_le(const uint8_t *p) {
	return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) |
		   ((uint32_t)p[3] << 24);
}

static void free_list(SDItem *list, uint32_t n) {
	if (!list)
		return;
	for (uint32_t i = 0; i < n; i++)
		free(list[i].contentIds);
	free(list);
}

SDItem *get_SDItems_list_from_file(uint32_t *size, uint8_t *err) {
	const char filepath[] = "0:/data.bin";
	*err = 0;
	*size = 0;
	FIL file;
	FRESULT res = f_open(&file, filepath, FA_READ);
	if (res != FR_OK) {
		*err = OPEN_ERROR;
		return NULL;
	}

	SDItemList = NULL;

	uint32_t version = 0;
	UINT br;
	res = f_read(&file, &version, sizeof(uint32_t), &br);
	if (res != FR_OK || br != sizeof(uint32_t)) {
		f_close(&file);
		*err = READ_ERROR;
		return NULL;
	}
	if (version != SERIAL_VERSION) {
		f_close(&file);
		*err = SERIAL_VERSION_ERROR;
		return NULL;
	}

	uint32_t nb_items = 0;
	res = f_read(&file, &nb_items, sizeof(uint32_t), &br);
	if (res != FR_OK) {
		f_close(&file);
		free(SDItemList);
		*err = READ_ERROR;
		return NULL;
	}

	SDItemList = calloc(nb_items, sizeof(SDItem));
	if (!SDItemList) {
		*err = ALLOC_ERROR;
		f_close(&file);
		free(SDItemList);
		return NULL;
	}

	ProgressBar pb = initProgressBar(
		SCREEN_W / 2 - 120 / 2, SCREEN_H * 3 / 4, 120, 8, (int)nb_items,
		rgb888_to_rgb565(127, 127, 127), rgb888_to_rgb565(0, 255, 0));

	for (uint32_t i = 0; i < nb_items; i++) {
		SDItem *item = (SDItemList + i);
		item->contentIds = NULL;
		item->size = 0;
		item->slot = -1;
		uint8_t raw[ITEM_SIZE];
		res = f_read(&file, raw, ITEM_SIZE, &br);
		if (res != FR_OK || br != ITEM_SIZE) {
			f_close(&file);
			free(SDItemList);
			*err = READ_ERROR;
			return NULL;
		}

		item->id = (int)read_u32_le(raw);
		item->parentId = (int)read_u32_le(raw + 4);
		memcpy(item->itemname, raw + 8, NAME_MAX_LEN);
		item->itemname[NAME_MAX_LEN - 1] = 0;
		item->type = (raw[8 + NAME_MAX_LEN] == 0x10) ? 1 : 0;
		item->data = raw[8 + NAME_MAX_LEN + 1] | raw[8 + NAME_MAX_LEN + 2] << 8;

		if ((uint32_t)item->id != i || (int)item->parentId > (int)i) {
			f_close(&file);
			free_list(SDItemList, nb_items);
			*err = FORMAT_ERROR;
			return NULL;
		}

		if (0 <= item->parentId) {
			SDItem *parent = &SDItemList[item->parentId];
			int *tmp =
				realloc(parent->contentIds, (parent->size + 1) * sizeof(int));
			if (!tmp) {
				f_close(&file);
				free_list(SDItemList, nb_items);
				*err = ALLOC_ERROR;
				return NULL;
			}
			parent->contentIds = tmp;
			parent->contentIds[parent->size++] = item->id;
		}
		updateProgressBar(&pb, i);
		drawProgressBar(pb);
		(*size)++;
	}

	f_close(&file);

	return SDItemList;
}

char *get_path(int ItemID) {
	if (!SDItemList || ItemID < 1)
		return NULL;

	size_t len = 13;
	for (int id = ItemID; id; id = SDItemList[id].parentId) {
		size_t n = strlen(SDItemList[id].itemname);
		if (n)
			len += n + 1;
	}

	char *path = malloc(len + 1);
	if (!path)
		return NULL;
	path[len] = '\0';

	size_t pos = len;
	for (int id = ItemID; id; id = SDItemList[id].parentId) {
		const SDItem *it = &SDItemList[id];
		size_t n = strlen(it->itemname);
		if (!n)
			continue;
		pos -= n;
		memcpy(path + pos, it->itemname, n);
		path[--pos] = '/';
	}

	memcpy(path, "0:/Skylanders", 13);
	return path;
}

/*
typedef struct SDItem {
	int id;
	int parentId; // 0 if root
	char itemname[NAME_MAX_LEN];
	uint8_t type; // 0 : file, 1 : folder
	int *contentIds; // if folder
	size_t size; // if folder
	uint8_t data;
	int slot; // -1 unused (use only if file)
} SDItem;
*/