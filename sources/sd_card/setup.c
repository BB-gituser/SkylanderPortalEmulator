#include "sd_card/setup.h"

static FATFS fs;
FRESULT setup_sd_card() {
	FRESULT fr = f_mount(&fs, "0:", 1);
	return fr;
}