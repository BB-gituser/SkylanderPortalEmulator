#include "utils/log.h"

#include "pico/mutex.h"
#include "pico/rand.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static FIL log_file;
static bool is_open = false;
static mutex_t log_mutex;
static bool mutex_inited = false;

static void ensure_mutex_init(void) {
	if (!mutex_inited) {
		mutex_init(&log_mutex);
		mutex_inited = true;
	}
}


uint32_t log_generate_uid(void) {
	uint32_t uid = get_rand_32();
	if (uid == 0u) {
		uid = 1u;
	}
	return uid;
}

FRESULT log_init() {
	uint32_t uid = log_generate_uid();
	ensure_mutex_init();
	mutex_enter_blocking(&log_mutex);

	if (uid == 0u) {
		uid = log_generate_uid();
	}

	if (is_open) {
		f_close(&log_file);
		is_open = false;
	}

	char filepath[64];
	int written = snprintf(filepath, sizeof(filepath), "%slog%lu.log", LOG_PATH,
						   (unsigned long)uid);
	if (written < 0 || (size_t)written >= sizeof(filepath)) {
		mutex_exit(&log_mutex);
		return FR_INVALID_NAME;
	}

	FRESULT res = f_open(&log_file, filepath, FA_WRITE | FA_CREATE_ALWAYS);
	if (res == FR_OK) {
		is_open = true;
		f_sync(&log_file);
	}

	mutex_exit(&log_mutex);
	return res;
}

FRESULT add_log(const char *log) {
	if (log == NULL) {
		return FR_INVALID_PARAMETER;
	}

	ensure_mutex_init();
	mutex_enter_blocking(&log_mutex);

	if (!is_open) {
		mutex_exit(&log_mutex);
		return FR_NOT_READY;
	}

	char buf[LOG_MAX_SIZE]  = {0};

	snprintf(buf, LOG_MAX_SIZE - 1, "%s\n", log);

	UINT bw = 0;
	int len = strlen(buf);
	FRESULT res = f_write(&log_file, buf, len, &bw);
	if (res == FR_OK && bw != (UINT)len) {
		res = FR_DISK_ERR;
	}

	if (res == FR_OK) {
		res = f_sync(&log_file);
	}

	mutex_exit(&log_mutex);
	return res;
}

FRESULT close_log(void) {
	ensure_mutex_init();
	mutex_enter_blocking(&log_mutex);

	if (!is_open) {
		mutex_exit(&log_mutex);
		return FR_OK;
	}

	f_sync(&log_file);
	FRESULT res = f_close(&log_file);
	is_open = false;

	mutex_exit(&log_mutex);
	return res;
}