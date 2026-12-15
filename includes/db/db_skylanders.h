#ifndef DB_DB_SKYLANDERS_H
#define DB_DB_SKYLANDERS_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    SPYRO_S_ADVENTURE = 0,
    GIANTS,
    SWAP_FORCE,
    TRAP_TEAM,
    SUPERCHARGERS,
    IMAGINATOR,
    OTHER_GAME
} SERIES;

typedef enum {
    SKY_ELEM_NONE = 0,
    SKY_ELEM_UNKNOWN,
    SKY_ELEM_AIR,
    SKY_ELEM_EARTH,
    SKY_ELEM_FIRE,
    SKY_ELEM_WATER,
    SKY_ELEM_MAGIC,
    SKY_ELEM_TECH,
    SKY_ELEM_LIFE,
    SKY_ELEM_UNDEAD,
    SKY_ELEM_LIGHT,
    SKY_ELEM_DARK,
    SKY_ELEM_KAOS,
    SKY_ELEM_COUNT
} ELEMENTS;

typedef struct skylander_db_item {
	uint32_t id;
	uint32_t variant;
	const char name[64];
	SERIES serie;
	ELEMENTS element;
} skylander_db_item;

extern skylander_db_item skylander_db[572];

// functions

skylander_db_item *get_skylander_item_from_id_variantId(uint32_t id, uint32_t variantId);

#endif // DB_DB_SKYLANDERS_H