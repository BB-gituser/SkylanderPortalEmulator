#ifndef USB_MANAGER_H
#define USB_MANAGER_H

#include "utils/queue.h"

void tud_task_();
void send_queue_item(void);
void send_report(const uint8_t *report);
void init_send_queue();

#endif // USB_MANAGER_H