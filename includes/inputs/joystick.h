#ifndef INPUTS_JOYSTICK_H
#define INPUTS_JOYSTICK_H

#define PIN_X               26                 // GP26 / ADC0
#define PIN_Y               27                 // GP27 / ADC1
#define PIN_BUTTON          16                 // GP16

#define TIME_WAIT 200

typedef struct {
    int right;
    int left;
    int bottom;
    int top;
    int press;
	int buttons[4];
} JoystickStat;

void init_joystick();

JoystickStat joystick_get();

#endif // INPUTS_JOYSTICK_H