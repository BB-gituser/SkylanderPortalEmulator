#include "app/app.h"
#include "app/menu.h"

int selectionIndex = 0;
int currentMenu = 0; //      0 : main menu
					 //      1 : select figurine
					 //      2 : figurine menu

void app_task() { menu_screen_refresh(); }