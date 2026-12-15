#include <stdbool.h>

#include "hardware/adc.h"
#include "hardware/gpio.h"

#include "inputs/joystick.h"
#include "utils/utils.h"

void init_joystick() {
	gpio_init(PIN_BUTTON);
	gpio_set_dir(PIN_BUTTON, GPIO_IN);
	gpio_pull_up(PIN_BUTTON);

	adc_init();
	adc_gpio_init(26);
	adc_gpio_init(27);
}

uint32_t last = 0;

JoystickStat joystick_get() {
	JoystickStat out;
	if (last + TIME_WAIT < cur_time()) {
		last = cur_time();
		adc_select_input(0);
		int xValue = adc_read();

		adc_select_input(1);
		int yValue = adc_read();

		out.press = (int)(!gpio_get(PIN_BUTTON));

		out.left = (xValue < 1500) ? 1 : 0;
		out.right = (xValue > 2500) ? 1 : 0;
		out.top = (yValue < 1500) ? 1 : 0;
		out.bottom = (yValue > 2500) ? 1 : 0;
		for (int i = 0; i < 4; i++)
			out.buttons[i] = 0;
		return out;
	} else {
		out.left = 0;
		out.right = 0;
		out.top = 0;
		out.bottom = 0;
		out.press = 0;
		for (int i = 0; i < 4; i++)
			out.buttons[i] = 0;
		return out;
	}
}