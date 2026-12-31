#ifndef PLAYER_H
#define PLAYER_H

#include <stdint.h>
#include "input.h"

// Movement Directions
#define DIR_NONE  0
#define DIR_LEFT  1
#define DIR_RIGHT 2
#define DIR_UP    3
#define DIR_DOWN  4

// Runner states matching loderunner-ng
#define RSTATE_CLIMB_LEFT  0
#define RSTATE_CLIMB_RIGHT 1
#define RSTATE_DIG_LEFT    2
#define RSTATE_DIG_RIGHT   3
#define RSTATE_FALL_LEFT   4
#define RSTATE_FALL_RIGHT  5
#define RSTATE_LEFT        6
#define RSTATE_RIGHT       7
#define RSTATE_STOP        8
#define RSTATE_UPDOWN      9

extern int16_t start_grid_x;
extern int16_t start_grid_y;

// Called at 60 Hz to update the visual scroll positions
void player_update_motion(void);

// Called at 23 Hz to poll direction and perform logic checks
void player_tick_logic(const input_actions_t *actions);
void player_die(void);
void restart_level(void);
void clear_all_holes(void);
void save_original_map(void);
void reload_level(void);
void reveal_hidden_ladders(void);

extern uint8_t current_level;
extern bool level_started;
extern bool title_screen_active;
extern bool game_paused;
extern bool game_over;
extern bool stuck_guard_gold_safeguard_active;
extern uint32_t player_score;
extern uint8_t player_lives;
void load_level(uint8_t lvl);
void load_next_level(void);
void reset_player_input_state(void);
void update_hud(void);

#endif // PLAYER_H
