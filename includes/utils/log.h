#ifndef UTILS_LOG_H
#define UTILS_LOG_H

#include <stdbool.h>
#include <stdint.h>
#include "ff.h"

#define LOG_PATH            "0:/sys/logs/"
#define LOG_SYS_DIR         "0:/sys"
#define LOG_DIR_NO_SLASH    "0:/sys/logs"
#define LOG_MAX_SIZE        256

FRESULT log_init();

FRESULT add_log(const char *log);

FRESULT close_log(void);

#endif // UTILS_LOG_H