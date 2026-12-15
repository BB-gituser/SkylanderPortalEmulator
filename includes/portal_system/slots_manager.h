#ifndef PORTAL_SYSTEM_SLOTS_MANAGER_H
#define PORTAL_SYSTEM_SLOTS_MANAGER_H

#define SKYLANDER_FILE_SIZE 1024

#define MAX_SKYLANDER_COUNT 16 // nombre de slots virtuels

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

#include "ff.h"

#include "db/db_skylanders.h"
#include "sd_card/explorer.h"

typedef enum {
    EMPTY,
    JUST_ADDED,
    PRESENT,
    JUST_REMOVED
} SLOT_STAT;

typedef struct {
    int fileID; // init to -1
    SLOT_STAT statut; // init to empty
    FIL *file; // init to NULL
    skylander_db_item *skylander; // init to NULL
} Slot;

typedef struct {
    Slot *slots; //  MAX_SKYLANDER_COUNT slots
    int head; // index of the first unused slot
} SlotsList;

typedef struct {
    uint8_t raw_data[SKYLANDER_FILE_SIZE];
    uint32_t uid;
    uint16_t character_id;
    uint16_t variant_id;
} SkylanderDump;

SlotsList *init_slots(); // return a list of MAX_SKYLANDER_COUNT slots

Slot *get_slot_from_index(int index);

void unload_slot(int slotIndex);

int load_slot(int *slotIndex, int fileIndex);

int get_index_of_file(int fileIndex);

extern SlotsList *slotsList;


#endif