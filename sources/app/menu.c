#include <string.h>

#include "app/menu.h"

#include "ST7735_TFT.h"
#include "constants.h"
#include "ff.h"
#include "hw.h"
#include "inputs/joystick.h"
#include "portal_system/utils.h"
#include "sd_card/explorer.h"
#include "ui/display.h"
#include "usb/usb.h"
#include "usb/usb_manager.h"
#include "utils/utils.h"

#include "app/app.h"
#include "utils/stack.h"

uint32_t next_refresh = 0; // fps
int reset_menu = 1;		   // need to reset
int scroll_index = 0;
int figureIndex = 0;

int currentFolder = -1;

static void wait(uint32_t t) { // set next_refresh to current time + t (ms)
	next_refresh = cur_time() + t;
}

void resetMenu() { setScreenColor(ST7735_BLACK); }

void drawListMenu(menuListInfos menu) {
	const char *title = menu.title;
	char **items = menu.items;
	size_t nb_items = menu.nb_items;
	const char *details = menu.details ? menu.details : "< to return";

	fillRoundRect(0, 0, SCREEN_W, 20, 15, rgb888_to_rgb565(150, 150, 150));
	fillRectangle(0, 0, SCREEN_W, 10, rgb888_to_rgb565(150, 150, 150));
	drawText(10, 5, title, rgb888_to_rgb565(255, 0, 0),
			 rgb888_to_rgb565(150, 150, 150), 2);
	drawText(2, 24, details, ST7735_BLUE, ST7735_BLACK, 1);
	int start_index = 0;
	if (selectionIndex >= MAX_VISIBLE_ITEMS) {
		start_index = selectionIndex - MAX_VISIBLE_ITEMS + 1;
	}
	for (int i = 0; i < MAX_VISIBLE_ITEMS && (start_index + i) < nb_items;
		 i++) {
		int idx = start_index + i;
		int y_pos = 36 + (i * 14);

		if (idx == selectionIndex) {
			drawText(4, y_pos, ">", ST7735_YELLOW, ST7735_BLACK, 1);
			drawText(14, y_pos, items[idx], ST7735_YELLOW, ST7735_BLACK, 1);
		} else {
			drawText(4, y_pos, ">", ST7735_BLACK, ST7735_BLACK, 1);
			drawText(14, y_pos, items[idx], ST7735_WHITE, ST7735_BLACK, 1);
		}
	}
}

void draw_slide() {
	if (selectionIndex == 0) {
		fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
					  rgb888_to_rgb565(127, 127, 127));
		drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
					  rgb888_to_rgb565(0, 255, 0));
		// fillRoundRect(SCREEN_W / 2 - 10, (SCREEN_H - 35) / 2 + 35, SCREEN_W /
		// 2 + 10, 10, 5, rgb888_to_rgb565(0, 255, 0));
		int centre_x = 10 + (SCREEN_W - 20) / 2;
		int centre_y = 35 + (SCREEN_H - 45) / 2;
		fillRoundRect(centre_x - 40, centre_y - 10, 80, 20, 10,
					  rgb888_to_rgb565(0, 255, 0));
		fillRoundRect(centre_x - 10, centre_y - 40, 20, 80, 10,
					  rgb888_to_rgb565(0, 255, 0));
	} else if (selectionIndex == 1) { // doc
		fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
					  rgb888_to_rgb565(127, 127, 127));
		drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
					  rgb888_to_rgb565(0, 0, 0));
		drawText(15, 40, "not", rgb888_to_rgb565(0, 0, 0),
				 rgb888_to_rgb565(127, 127, 127), 2);
		drawText(15, 80, "implemented", rgb888_to_rgb565(0, 0, 0),
				 rgb888_to_rgb565(127, 127, 127), 2);
	} else {
		int nloaded_slots = get_nloaded_slots();
		int slot_i = get_loaded_slot_from_index_loaded(selectionIndex - 2);
		if (slot_i == -1)
			return;
		Slot *slot = get_slot_from_index(slot_i);
		if (!slot)
			return;
		skylander_db_item *fig = slot->skylander;

		const char *filename = NULL;
		switch (fig->element) {
		case SKY_ELEM_NONE:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(128, 128, 128));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(64, 64, 64));
			filename = "none";
			break;

		case SKY_ELEM_AIR:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(135, 206, 250));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(70, 130, 180));
			filename = "air";
			break;

		case SKY_ELEM_EARTH:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(139, 69, 19));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(92, 51, 23));
			filename = "earth";
			break;

		case SKY_ELEM_FIRE:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(255, 69, 0));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(178, 34, 34));
			filename = "fire";
			break;

		case SKY_ELEM_WATER:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(30, 144, 255));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(0, 0, 128));
			filename = "water";
			break;

		case SKY_ELEM_MAGIC:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(138, 43, 226));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(75, 0, 130));
			filename = "magic";
			break;

		case SKY_ELEM_TECH:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(192, 192, 192));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(105, 105, 105));
			filename = "tech";
			break;

		case SKY_ELEM_LIFE:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(50, 205, 50));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(34, 139, 34));
			filename = "life";
			break;

		case SKY_ELEM_UNDEAD:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(47, 79, 79));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(0, 0, 0));
			filename = "undead";
			break;

		case SKY_ELEM_LIGHT:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(255, 255, 0));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(218, 165, 32));
			filename = "light";
			break;

		case SKY_ELEM_DARK:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(40, 40, 40));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(10, 10, 10));
			filename = "dark";
			break;

		case SKY_ELEM_KAOS:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(139, 0, 139));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(75, 0, 130));
			filename = "kaos";
			break;

		case SKY_ELEM_UNKNOWN:
		case SKY_ELEM_COUNT:
		default:
			fillRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(50, 50, 50));
			drawRoundRect(10, 35, SCREEN_W - 20, SCREEN_H - 45, 15,
						  rgb888_to_rgb565(100, 100, 100));
			filename = NULL;
			break;
		}
		if (filename != NULL) {
			char filepath[64];
			snprintf(filepath, sizeof(filepath), "0:/pictures/%s.bmp",
					 filename);
			bmpDraw(15, 40, (uint8_t *)filepath);
		}
		setTextWrap(true);
		drawText(15, 80, fig->name, rgb888_to_rgb565(0, 0, 0),
				 rgb888_to_rgb565(255, 255, 255), 2);

		setTextWrap(false);
	}
}

void init_menu() { resetMenu(); }

void render_figurine_menu() {
	if (figureIndex == -1) {
		currentMenu = 0;
		reset_menu = 1;
		next_refresh = 1;
		show_info("ERROR", "No figs", 0xff00);
		wait(1000);
		return;
	}

	JoystickStat s = joystick_get();
	if (s.top) {
		selectionIndex = (selectionIndex == 0) ? 0 : selectionIndex - 1;
		if (selectionIndex < 0)
			selectionIndex = 0;
		reset_menu = 1;
	} else if (s.bottom) {
		selectionIndex = (selectionIndex == 2) ? 2 : selectionIndex + 1;
		reset_menu = 1;
	}
	if (s.press) {
		reset_menu = 1;
		if (selectionIndex == 0) {
			reset_menu = 1;
			currentMenu = 0;
			return;
		}
		if (selectionIndex == 1) {
			int slot_i = get_loaded_slot_from_index_loaded(figureIndex);
			if (slot_i == -1) {
				show_info("ERRORS", "fail on unload figurine", 0xffff);
				wait(1000);
				return;
			}
			unload_slot(slot_i);
			show_info("UNLOAD", "UNLOAD SUCCESS", 0xffff);
			wait(1000);
			reset_menu = 1;
			currentMenu = 0;
			selectionIndex = 0;
			return;
		}
		if (selectionIndex == 2) {
		}
	}

	if (!reset_menu) {
		return;
	}
	resetMenu();
	reset_menu = 0;

	int nloaded_slots = get_nloaded_slots();
	int slot_i = get_loaded_slot_from_index_loaded(figureIndex);
	if (slot_i == -1) {
		show_info("NO figures", "bad index", 0xffff);
		wait(1000);
	}
	Slot *slot = get_slot_from_index(slot_i);
	if (!slot || !slot->skylander) {
		show_info("NO figures", "bad index", 0xffff);
		currentMenu = 0;
		selectionIndex = 0;
		reset_menu = 1;
		wait(1000);
		return;
	}
	skylander_db_item *fig = slot->skylander;

	char title[64] = {0};
	snprintf(title, 64, "menu %s", fig->name);

	char *items[] = {"back to menu", "unload", "infos"};

	menuListInfos menuInfos;
	menuInfos.title = title;
	menuInfos.details = NULL;
	menuInfos.items = items;
	menuInfos.nb_items = 3;
	drawListMenu(menuInfos);
}

void render_main_menu() {
	JoystickStat s = joystick_get();
	if (s.left) {
		selectionIndex = selectionIndex == 0 ? 0 : selectionIndex - 1;
		reset_menu = 1;
	} else if (s.right) {
		selectionIndex = selectionIndex == 1 + get_nloaded_slots()
							 ? 1 + get_nloaded_slots()
							 : selectionIndex + 1;
		reset_menu = 1;
	}
	if (s.press) {
		reset_menu = 1;
		if (selectionIndex == 0) {
			reset_menu = 1;
			currentMenu = 2;
			return;
		}
		if (selectionIndex == 1) {
			scroll_index = 0;
			currentMenu = 1;
			return;
		} else {
			figureIndex = selectionIndex - 2;
			currentMenu = 3;
			reset_menu = 1;
			selectionIndex = 0;
			return;
		}
	}

	// draw

	if (!reset_menu) {
		return;
	}
	resetMenu();
	reset_menu = 0;

	fillRoundRect(0, 0, SCREEN_W, 30, 15, rgb888_to_rgb565(150, 150, 150));
	fillRectangle(0, 0, SCREEN_W, 10, rgb888_to_rgb565(150, 150, 150));
	drawText(0, 10, "SKYPORTALEMUL", rgb888_to_rgb565(255, 255, 0),
			 rgb888_to_rgb565(150, 150, 150), 2);

	draw_slide();
	reset_menu = 0;
	// next_refresh = 0;
}

void select_file_render_menu() {
	if (currentFolder == -1) {
		currentFolder = 0;
	}

	SDItem *folder = (SDItemList + currentFolder);
	int max_select = folder->size;

	JoystickStat s = joystick_get();
	if (s.top) {
		reset_menu = 1;
		selectionIndex > 0 ? selectionIndex -= 1 : 0;
	}
	if (s.bottom) {
		reset_menu = 1;
		selectionIndex < max_select - 1 ? selectionIndex += 1 : max_select - 1;
	}
	if (s.left) {
		reset_menu = 1;
		selectionIndex = 0;
		if (folder->parentId == -1) {
			currentMenu = 0;
			currentFolder = -1;
		} else {
			currentFolder = folder->parentId;
		}
		return;
	}
	if (s.press) {
		reset_menu = 1;
		SDItem *selectedItem =
			(SDItemList + *((folder->contentIds) + selectionIndex));
		if (selectedItem->type == 1) { // folder
			currentFolder = selectedItem->id;
			selectionIndex = 0;
			next_refresh = 1;
			return;
		} else { // file
			if (file_is_used_by_index(selectedItem->id)) {
				show_info("ERROR", "file already used", ST7735_RED);
				wait(2000);
				return;
			}
			int index_;
			int res = load_slot(&index_, selectedItem->id);
			if (res) {
				char text[128] = {0};
				snprintf(text, 128, "an error occured : %d\npaths : `%s`", res,
						 get_path(selectedItem->id));
				show_info("ERROR", text, ST7735_RED);
				wait(2000);
				return;
			}
			selectedItem->slot = index_;
			reset_menu = 1;
			selectionIndex = 0;
			currentMenu = 0;
			currentFolder = -1;
			show_info("SUCCESS", "Skylanders is loaded", ST7735_GREEN);
			wait(2000);
			return;
		}
	}

	if (!reset_menu) {
		return;
	}
	resetMenu();
	reset_menu = 0;

	char *items[max_select];

	int pos = 0;
	for (int i = 0; i < max_select; i++) {
		*(items + pos) = (SDItemList + *((folder->contentIds) + pos))->itemname;
		pos++;
	}
	resetMenu();
	menuListInfos menuInfos;
	menuInfos.title = "SELECT FILE";
	menuInfos.details = NULL;
	menuInfos.items = items;
	menuInfos.nb_items = max_select;
	drawListMenu(menuInfos);
	next_refresh = 0;
}

void menu_screen_refresh() {
	if (cur_time() <= next_refresh)
		return;
	next_refresh = cur_time() + 1000 / 24;

	if (currentMenu == 0)
		render_main_menu();

	else if (currentMenu == 1) {
		currentMenu = 0;
	}

	else if (currentMenu == 2) {
		select_file_render_menu();
	}

	else if (currentMenu == 3) {
		render_figurine_menu();
	}
}
