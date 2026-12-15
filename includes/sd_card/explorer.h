#ifndef SD_CARD_EXPLORER_H
#define SD_CARD_EXPLORER_H

#define NAME_MAX_LEN 			53
#define ITEM_SIZE 				(11 + NAME_MAX_LEN)
#define SERIAL_VERSION  		((uint32_t)0b10)

#define OPEN_ERROR 				(0b1 << 0)
#define READ_ERROR 				(0b1 << 1)
#define SERIAL_VERSION_ERROR	(0b1 << 2)
#define ALLOC_ERROR				(0b1 << 3)
#define FORMAT_ERROR          	(0b1 << 4) 


#include <stddef.h>

typedef struct SDItem {
	int id;
	int parentId; // 0 if root
	char itemname[NAME_MAX_LEN];
	uint8_t type; // 0 : file, 1 : folder
	int *contentIds; // if folder
	size_t size; // if folder
	uint16_t data;
	int slot; // -1 unused (use only if file)
} SDItem;


uint8_t *get_dir_as_bin(const char *dirPath, uint32_t *size);

SDItem *get_SDItems_list_from_file(uint32_t *size, uint8_t *err);

char *get_path(int ItemID);

extern SDItem *SDItemList;

#endif // SD_CARD_EXPLORER_H