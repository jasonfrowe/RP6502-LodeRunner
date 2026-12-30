#ifndef MENUS_H
#define MENUS_H

#include <stdbool.h>
#include <stdint.h>

// The title, the options, pause and the end of a game. Text is in the game's own font, on panels of 10x11 tiles.

void menus_init(void); // the menus' colours, and the best score from the drive

void show_title(void); // the menu under the title picture; the picture is tile_mode_2's
void show_pause(void);
void show_results(void);

// Once a frame while there's no play. True if the player wants to quit.
bool menus_update(void);

#endif // MENUS_H
