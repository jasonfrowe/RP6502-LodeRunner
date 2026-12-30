#ifndef INPUT_H
#define INPUT_H

#include <stdint.h>

typedef struct input_actions_s {
    unsigned char up;
    unsigned char down;
    unsigned char left;
    unsigned char right;
    unsigned char land;
    unsigned char flip;
    unsigned char fire;
    unsigned char bomb;
    unsigned char start;
} input_actions_t;

// For the menus: what has gone down since the last frame. The directions repeat when they're held.
enum {
    PRESS_UP     = 0x01,
    PRESS_DOWN   = 0x02,
    PRESS_LEFT   = 0x04,
    PRESS_RIGHT  = 0x08,
    PRESS_FIRE   = 0x10, // A or X, Enter, Space, or a key that digs
    PRESS_BACK   = 0x20, // B
    PRESS_PAUSE  = 0x40, // Start or P
    PRESS_ESC    = 0x80,
    PRESS_SELECT = 0x100 // Select or H
};
extern uint16_t pressed;

void input_swallow(void); // what's held isn't an action until it's let go

void input_init(void);
void input_poll(input_actions_t *actions);
const input_actions_t *input_last_actions(void);

#endif // INPUT_H
