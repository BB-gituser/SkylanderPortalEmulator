#ifndef APP_MENU_H
#define APP_MENU_H

#include <stddef.h>

#define MAX_VISIBLE_ITEMS 6

typedef struct {
    const char *title;
    const char *details; // can be NULL
    char **items;
    size_t nb_items;
} menuListInfos;

void init_menu();

void menu_screen_refresh();

#endif // APP_MENU_H