#include <rp6502.h>
#include "xram.h"
#include <fcntl.h>
#include <string.h>
#include <unistd.h>
#include "constants.h"
#include "input.h"
#include "menus.h"
#include "opl.h"
#include "player.h"
#include "sound.h"
#include "tile_mode_2.h"

#define BEST_FILE "LODERUN.DAT"

#define DEFAULT_LIVES 5
#define MAX_LIVES 99
#define MAX_LEVEL 150

static enum { TITLE, OPTIONS, CONTROLS, PAUSE, RESULTS } screen;

static uint8_t starting_lives = DEFAULT_LIVES;
static uint8_t starting_level = 1;
static uint32_t best_score = 0;
static uint8_t best_level = 0;
static uint8_t chosen;
static uint16_t timer;

// ---------------------------------------------------------------------------
// Tiles and text
// ---------------------------------------------------------------------------
#define TILE_BLANK 56       // opaque
#define TILE_DIGITS 1       // red
#define TILE_LETTERS 11
#define FONT_COUNT 45       // digits, letters and signs
#define TILE_BRIGHT 191     // a yellow copy of the font follows the pictures
#define TILE_BRICK (TILE_BRIGHT + FONT_COUNT)
#define COLOR_BRIGHT 14
#define COLOR_FRAME 4 // dark red, unlike the bricks of the level

static unsigned map;        // what's drawn on
static uint8_t map_width;

static void make_tiles(void)
{
    // A tile is 128 bytes, two pixels in each. Colours 0 and 1 are the background.
    for (uint16_t i = 0; i < FONT_COUNT * 128u; i++) {
        RIA.addr0 = TEXT_TILES_DATA + i;
        uint8_t b = RIA.rw0;
        if ((b & 0xF0) > 0x10) b = (b & 0x0F) | (COLOR_BRIGHT << 4);
        if ((b & 0x0F) > 0x01) b = (b & 0xF0) | COLOR_BRIGHT;
        RIA.addr0 = TEXT_TILES_DATA + TILE_BRIGHT * 128u + i;
        RIA.rw0 = b;
    }
    for (uint8_t i = 0; i < 128; i++) {
        RIA.addr0 = TILE_DATA + MAP_TILE_BRICK * 128u + i;
        uint8_t b = RIA.rw0;
        b = (b & 0xF0 ? COLOR_FRAME << 4 : 0x10) | (b & 0x0F ? COLOR_FRAME : 0x01);
        RIA.addr0 = TEXT_TILES_DATA + TILE_BRICK * 128u + i;
        RIA.rw0 = b;
    }
}

static uint8_t tile_of(char c)
{
    if (c >= '0' && c <= '9') return c - '0' + TILE_DIGITS;
    if (c >= 'A' && c <= 'Z') return c - 'A' + TILE_LETTERS;
    switch (c) {
    case '.': return 37;
    case '<': return 38;
    case '>': return 39;
    case '-': return 40;
    case ':': return 44;
    }
    return TILE_BLANK;
}

static void draw_text(uint8_t x, uint8_t y, const char *str, bool bright)
{
    RIA.addr0 = map + (unsigned)y * map_width + x;
    RIA.step0 = 1;
    for (; *str; str++) {
        uint8_t tile = tile_of(*str);
        RIA.rw0 = bright && tile != TILE_BLANK ? tile + TILE_BRIGHT : tile;
    }
}

static void draw_number(uint8_t x, uint8_t y, uint32_t value, uint8_t digits, bool bright)
{
    char buf[8];
    buf[digits] = '\0';
    while (digits) {
        buf[--digits] = (char)('0' + value % 10);
        value /= 10;
    }
    draw_text(x, y, buf, bright);
}

// A panel framed with bricks, in the middle of the playfield. The text plane shows it, in front of the sprites.
static void open_panel(uint8_t w, uint8_t h, const char *heading)
{
    map = PANEL_MAP_DATA;
    map_width = w;
    RIA.addr0 = map;
    RIA.step0 = 1;
    for (uint8_t y = 0; y < h; y++)
        for (uint8_t x = 0; x < w; x++)
            RIA.rw0 = x == 0 || y == 0 || x == w - 1 || y == h - 1 ? TILE_BRICK : TILE_BLANK;
    draw_text((w - (uint8_t)strlen(heading)) / 2, 2, heading, true);

    xram0_struct_set(TEXT_CONFIG, mode2_config_t, x_pos_px, (SCREEN_WIDTH - w * TILE_SIZE_X) / 2);
    xram0_struct_set(TEXT_CONFIG, mode2_config_t, y_pos_px, 30 + (WORLD_HEIGHT_PX - h * TILE_SIZE_Y) / 2);
    xram0_struct_set(TEXT_CONFIG, mode2_config_t, width_tiles, w);
    xram0_struct_set(TEXT_CONFIG, mode2_config_t, height_tiles, h);
    xram0_struct_set(TEXT_CONFIG, mode2_config_t, xram_data_ptr, PANEL_MAP_DATA);
    xreg_vga_mode2(0x56A, TEXT_CONFIG, 2, 0, 0); // tiles of 10x11, as the playfield's
}

static void close_panel(void)
{
    text_plane_init();
}

// ---------------------------------------------------------------------------
// The best score: of games from level 1 with 5 lives
// ---------------------------------------------------------------------------
void menus_init(void)
{
    make_tiles();

    int fd = open(BEST_FILE, O_RDONLY);
    if (fd < 0) return;
    uint32_t score;
    uint8_t level;
    if (read(fd, &score, sizeof(score)) == sizeof(score) && read(fd, &level, 1) == 1 &&
        score <= 9999999UL && level >= 1 && level <= MAX_LEVEL) {
        best_score = score;
        best_level = level;
    }
    close(fd);
}

static bool note_score(void)
{
    if (starting_level != 1 || starting_lives != DEFAULT_LIVES || player_score <= best_score) return false;
    best_score = player_score;
    best_level = current_level;
    int fd = open(BEST_FILE, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd >= 0) {
        write(fd, &best_score, sizeof(best_score));
        write(fd, &best_level, 1);
        close(fd);
    }
    return true;
}

// ---------------------------------------------------------------------------
// The title: a line of choices under the picture
// ---------------------------------------------------------------------------
enum { TITLE_PLAY, TITLE_OPTIONS, TITLE_CONTROLS, TITLE_QUIT, TITLE_COUNT };
// QUIT is there only if a launcher started us: without one, exit() stops a MiSTer, a Pocket, RetroArch or a web page for good
static uint8_t title_count;

static void draw_title_menu(void)
{
    static const char *const names[TITLE_COUNT] = {"PLAY", "OPTIONS", "CONTROLS", "QUIT"};
    static const uint8_t columns[TITLE_COUNT] = {1, 6, 14, 23};

    map = HUD_MAP_DATA;
    map_width = HUD_TILES_WIDTH;
    for (uint8_t i = 0; i < title_count; i++) {
        draw_text(columns[i] - 1, 0, i == chosen ? ">" : " ", true);
        draw_text(columns[i], 0, names[i], i == chosen);
    }
    draw_text(27, 0, " ", false);
    if (title_count == TITLE_QUIT) draw_text(22, 0, "      ", false); // Its place, over the HUD's words

    draw_text(0, 1, "                            ", false);
    if (best_score) {
        draw_text(3, 1, "BEST", false);
        draw_number(8, 1, best_score, 7, false);
        draw_text(17, 1, "LEVEL", false);
        draw_number(23, 1, best_level, 3, false);
    }
}

static void open_title(uint8_t first)
{
    screen = TITLE;
    chosen = first;
    draw_title_menu();
}

void show_title(void)
{
    title_count = ria_attr_get(RIA_ATTR_LAUNCHER) > 0 ? TITLE_COUNT : TITLE_QUIT;
    title_screen_active = true;
    game_paused = false;
    game_over = false;
    current_level = 1;
    player_score = 0;
    load_level(1);
    music_init("ROM:loderun2");
    open_title(TITLE_PLAY);
}

static void start_game(void)
{
    title_screen_active = false;
    music_stop();
    current_level = starting_level;
    player_lives = starting_lives;
    player_score = 0;
    load_level(current_level); // this puts the title away, too
}

static void show_options(uint8_t first);
static void show_controls(void);

static bool update_title(void)
{
    uint8_t before = chosen;
    if (pressed & (PRESS_LEFT | PRESS_UP)) chosen = chosen ? chosen - 1 : title_count - 1;
    if (pressed & (PRESS_RIGHT | PRESS_DOWN)) chosen = chosen + 1 < title_count ? chosen + 1 : 0;
    if ((pressed & (PRESS_ESC | PRESS_BACK)) && title_count > TITLE_QUIT) chosen = TITLE_QUIT;
    if (chosen != before) draw_title_menu();

    if (pressed & (PRESS_FIRE | PRESS_PAUSE)) {
        switch (chosen) {
        case TITLE_PLAY: start_game(); break;
        case TITLE_OPTIONS: show_options(0); break;
        case TITLE_CONTROLS: show_controls(); break;
        case TITLE_QUIT: return true;
        }
    }
    return false;
}

static void back_to_title(uint8_t first)
{
    close_panel();
    title_picture();
    open_title(first);
}

// ---------------------------------------------------------------------------
// Options
// ---------------------------------------------------------------------------
enum { OPTION_LEVEL, OPTION_LIVES, OPTION_SAFEGUARD, OPTION_PLAY, OPTION_BACK, OPTION_COUNT };

static void draw_options(void)
{
    static const char *const names[OPTION_COUNT] = {"LEVEL", "LIVES", "GOLD SAFEGUARD", "PLAY", "BACK"};
    static const uint8_t rows[OPTION_COUNT] = {4, 5, 6, 7, 8};

    for (uint8_t i = 0; i < OPTION_COUNT; i++) {
        bool bright = i == chosen;
        draw_text(2, rows[i], bright ? ">" : " ", true);
        draw_text(4, rows[i], names[i], bright);
        if (i <= OPTION_SAFEGUARD) {
            draw_text(19, rows[i], bright ? "<" : " ", true);
            draw_text(24, rows[i], bright ? ">" : " ", true);
        }
    }
    draw_number(20, 4, starting_level, 3, chosen == OPTION_LEVEL);
    draw_number(21, 5, starting_lives, 2, chosen == OPTION_LIVES);
    draw_text(20, 6, stuck_guard_gold_safeguard_active ? " ON" : "OFF", chosen == OPTION_SAFEGUARD);

    // What the chosen one is about
    static const char *const hints[2][2] = {
        {"BEST SCORES COUNT FROM ", "LEVEL 1 WITH 5 LIVES   "},
        {"GUARDS STUCK IN PITS   ", "LOSE THEIR GOLD        "},
    };
    for (uint8_t i = 0; i < 2; i++) {
        const char *hint = chosen <= OPTION_LIVES ? hints[0][i] : chosen == OPTION_SAFEGUARD ? hints[1][i] : "                       ";
        draw_text(2, 10 + i, hint, false);
    }
}

static void show_options(uint8_t first)
{
    screen = OPTIONS;
    chosen = first;
    open_panel(27, 14, "OPTIONS");
    draw_options();
}

static uint8_t step(uint8_t value, uint8_t max, bool up)
{
    if (up) return value < max ? value + 1 : 1;
    return value > 1 ? value - 1 : max;
}

static void update_options(void)
{
    if (pressed & (PRESS_BACK | PRESS_ESC)) {
        back_to_title(TITLE_OPTIONS);
        return;
    }
    if (pressed & PRESS_PAUSE) {
        start_game();
        return;
    }
    if (!pressed) return;

    if (pressed & PRESS_UP) chosen = chosen ? chosen - 1 : OPTION_COUNT - 1;
    if (pressed & PRESS_DOWN) chosen = chosen + 1 < OPTION_COUNT ? chosen + 1 : 0;
    bool up = (pressed & (PRESS_RIGHT | PRESS_FIRE)) != 0;
    if (up || (pressed & PRESS_LEFT)) {
        switch (chosen) {
        case OPTION_LEVEL: starting_level = step(starting_level, MAX_LEVEL, up); break;
        case OPTION_LIVES: starting_lives = step(starting_lives, MAX_LIVES, up); break;
        case OPTION_SAFEGUARD: stuck_guard_gold_safeguard_active = !stuck_guard_gold_safeguard_active; break;
        }
    }
    if (pressed & PRESS_FIRE) {
        if (chosen == OPTION_PLAY) {
            start_game();
            return;
        }
        if (chosen == OPTION_BACK) {
            back_to_title(TITLE_OPTIONS);
            return;
        }
    }
    draw_options();
}

// ---------------------------------------------------------------------------
// Controls
// ---------------------------------------------------------------------------
static void show_controls(void)
{
    static const char *const text[] = {
        "           PAD     KEYS",
        "RUN CLIMB  STICK   ARROWS",
        "DIG LEFT   X       Z",
        "DIG RIGHT  A       X",
        "PAUSE      START   P ESC",
        "",
        "PAUSE TO RESTART A LEVEL",
        "FOR A LIFE, OR TO LEAVE.",
    };
    screen = CONTROLS;
    open_panel(28, 14, "CONTROLS");
    for (uint8_t i = 0; i < sizeof(text) / sizeof(text[0]); i++) draw_text(2, 4 + i, text[i], false);
}

// ---------------------------------------------------------------------------
// Pause
// ---------------------------------------------------------------------------
enum { PAUSE_RESUME, PAUSE_RESTART, PAUSE_TITLE, PAUSE_COUNT };

static void draw_pause(void)
{
    static const char *const names[PAUSE_COUNT] = {"RESUME", "RESTART LEVEL", "TITLE SCREEN"};
    for (uint8_t i = 0; i < PAUSE_COUNT; i++) {
        draw_text(2, 4 + i, i == chosen ? ">" : " ", true);
        draw_text(4, 4 + i, names[i], i == chosen);
    }
}

void show_pause(void)
{
    game_paused = true;
    music_pause();
    sound_play_fall(false);
    screen = PAUSE;
    chosen = PAUSE_RESUME;
    open_panel(20, 9, "PAUSED");
    draw_pause();
}

static void resume(void)
{
    game_paused = false;
    close_panel();
    music_resume();
    input_swallow();
}

static void update_pause(void)
{
    uint8_t before = chosen;
    if (pressed & (PRESS_BACK | PRESS_ESC | PRESS_PAUSE)) { // whatever is chosen
        resume();
        return;
    }
    if (pressed & PRESS_UP) chosen = chosen ? chosen - 1 : PAUSE_COUNT - 1;
    if (pressed & PRESS_DOWN) chosen = chosen + 1 < PAUSE_COUNT ? chosen + 1 : 0;
    if (chosen != before) draw_pause();
    if (pressed & PRESS_FIRE) {
        switch (chosen) {
        case PAUSE_RESUME: resume(); break;
        case PAUSE_RESTART:
            resume();
            restart_level();
            break;
        case PAUSE_TITLE:
            note_score();
            game_paused = false;
            show_title();
            break;
        }
    }
}

// ---------------------------------------------------------------------------
// The end of a game
// ---------------------------------------------------------------------------
#define RESULTS_TIME (30 * 60)
#define RESULTS_WAIT 30 // for who's still digging

void show_results(void)
{
    bool best = note_score();
    game_paused = false;
    game_over = true;
    screen = RESULTS;
    timer = 0;
    music_init("ROM:loderun");

    open_panel(20, 10, "GAME OVER");
    draw_text(3, 4, "SCORE", false);
    draw_number(10, 4, player_score, 7, false);
    draw_text(3, 5, "LEVEL", false);
    draw_number(14, 5, current_level, 3, false);
    if (best) {
        draw_text(3, 7, "A NEW BEST", true);
    } else if (best_score) {
        draw_text(3, 7, "BEST", false);
        draw_number(10, 7, best_score, 7, false);
    }
}

static void update_results(void)
{
    if (++timer < RESULTS_WAIT) return;
    if ((pressed & (PRESS_FIRE | PRESS_PAUSE | PRESS_BACK | PRESS_ESC)) || timer >= RESULTS_TIME) show_title();
}

// ---------------------------------------------------------------------------

bool menus_update(void)
{
    switch (screen) {
    case TITLE: return update_title();
    case OPTIONS: update_options(); break;
    case CONTROLS:
        if (pressed) back_to_title(TITLE_CONTROLS);
        break;
    case PAUSE: update_pause(); break;
    case RESULTS: update_results(); break;
    }
    return false;
}
