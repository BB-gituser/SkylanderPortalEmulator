#ifndef PORTAL_SYSTEM_UTILS_H
#define PORTAL_SYSTEM_UTILS_H

#include "ff.h"

#include <stdint.h>

#include "constants.h"
#include "portal_system/slots_manager.h"

FRESULT read_skylander_bin(FIL *fil, SkylanderDump *dump);

void send_status();
int get_nloaded_slots();
int get_loaded_slot_from_index_loaded(int index);
int file_is_used_by_index(int fileIndex);
void create_status(uint8_t out[MSG_SIZE]);
uint32_t calculate_sens_bitmask(void);

extern int sense_counter;

#endif // PORTAL_SYSTEM_UTILS_H