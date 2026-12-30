#ifndef CONSTANTS_H
#define CONSTANTS_H

// Screen dimensions
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240
#define SCREEN_WIDTH_D2 160
#define SCREEN_HEIGHT_D2 120

// Frame rate configuration
#define FPS 23


// Sprite data configuration
#define SPRITE_DATA_START       0x0000U            // Starting address in XRAM for sprite data

#define PLAYER_DATA            (SPRITE_DATA_START) // Address for main tile bitmap data
#define PLAYER_DATA_SIZE        0x1400U            // 5120 bytes (40 frames 16x16 at 4bpp)
#define PLAYER_SPRITE_SIZE_PX   16                 // Player sprite is 16x16 pixels
#define PLAYER_FRAME_SIZE       0x0080U            // 128 bytes per 16x16 4bpp frame
#define PLAYER_FRAME_COUNT      40                 // 40 frames
#define MAX_ENEMIES             5                  // Max number of enemies on screen at once

#define TILE_DATA              (PLAYER_DATA + PLAYER_DATA_SIZE) // Address for tile bitmap data
#define TILE_DATA_SIZE          0x1780U            // 6016 bytes 47 x 16x16 tiles at 4bpp)
#define TILE_SIZE_X             10                 // Tiles are 10 pixels wide
#define TILE_SIZE_Y             11                 // Tiles are 11 pixels high

#define TILEMAP_DATA           (TILE_DATA + TILE_DATA_SIZE) // Address for tilemap data
#define TILEMAP_DATA_SIZE       0x1DCU             // 476 bytes for tilemap data - is 28x17 (extra row at bottom for ground)
#define TILEMAP_WIDTH           28                 // Width of terrain tileset in pixels
#define TILEMAP_HEIGHT          16                 // Height of terrain tileset in pixels
#define WORLD_WIDTH_PX         (TILEMAP_WIDTH * TILE_SIZE_X)  // Total width of the world in pixels
#define WORLD_HEIGHT_PX        (TILEMAP_HEIGHT * TILE_SIZE_Y) // Total height of the world in pixels

#define TEXT_TILES_DATA        (TILEMAP_DATA + TILEMAP_DATA_SIZE) // Address for text tile bitmap data
#define TEXT_TILES_DATA_SIZE    0x5F80U           // 24320 bytes (191 frames 16x16 at 4bpp)

#define TEXT_TILES_ROOM         0x8000U           // 256 tiles: menus.c makes some more after the 191

#define TEXT_TILES_MAP_DATA     (TEXT_TILES_DATA + TEXT_TILES_ROOM) // Address for text tilemap data
#define TEXT_TILES_MAP_DATA_SIZE 0x12CU            // 300 bytes for text
#define TEXT_TILES_WIDTH         20                // 320/16 = 20 tiles per row for text layer  
#define TEXT_TILES_HEIGHT        15                // 240/16 = 15 tiles per column for text layer

#define HUD_MAP_DATA            (TEXT_TILES_MAP_DATA + TEXT_TILES_MAP_DATA_SIZE) // Address for HUD tilemap data
#define HUD_MAP_DATA_SIZE        0x38U             // 56 bytes for HUD tiles
#define HUD_TILES_WIDTH          28                // 28 tiles per row for HUD layer
#define HUD_TILES_HEIGHT         2                 // The second row is only the title's, for the best score

#define PANEL_MAP_DATA          (HUD_MAP_DATA + HUD_MAP_DATA_SIZE) // Address for the menus' panels
#define PANEL_MAP_DATA_SIZE      0x188U            // 392 bytes, 28x14 at most

#define SPRITE_DATA_END        (PANEL_MAP_DATA + PANEL_MAP_DATA_SIZE) // End address for sprite data

// Palette configurations
#define PLAYER_PALETTE_ADDR      0xFC00  // 16-color palette (32 bytes, 0xFC00-0xFC1F)
#define PLAYER_PALETTE_SIZE      0x0020  // 32 bytes for 16 colors at 2 bytes each
#define TILE_PALETTE_ADDR        0xFC20  // 16-color palette for tiles (32 bytes, 0xFC20-0xFC3F)
#define TILE_PALETTE_SIZE        0x0020  // 32 bytes for 16 colors at 2 bytes each
#define TEXT_PALETTE_ADDR        0xFC40  // 16-color palette for text tiles (32 bytes, 0xFC40-0xFC5F)
#define TEXT_PALETTE_SIZE        0x0020  // 32 bytes for 16 colors at 2 bytes each


// OPL2 sound chip configuration
#define OPL_XRAM_ADDR   0xFE00  // Native RIA OPL2 register page
#define OPL_SIZE        0x0100

// RIA input buffers are provided at fixed XRAM addresses.
#define GAMEPAD_INPUT   0xFF78  // 40 bytes for 4 gamepads
#define KEYBOARD_INPUT  0xFFA0  // 32 bytes keyboard bitfield

// Configs 
extern unsigned PLAYER_CONFIG; // Address in XRAM where player sprite config is stored, for updates
extern unsigned ENEMY_CONFIG;  // Address in XRAM where enemy sprite configs start, for updates
extern unsigned TILE_GROUND_CONFIG; // Address in XRAM where tile ground config is stored, for updates
extern unsigned TEXT_CONFIG; // Address in XRAM where text tile config is stored, for updates
extern unsigned HUD_CONFIG; // Address in XRAM where HUD config is stored, for updates

// Tile IDs in the tilemap data (maps/default.bin) for reference
#define MAP_TILE_EMPTY 0
#define MAP_TILE_BRICK 1
#define MAP_TILE_GOLD 2
#define MAP_TILE_HLADDER 43
#define MAP_TILE_LADDER 4
#define MAP_TILE_GUARD 44
#define MAP_TILE_RUNNER 45 // Player start position tile ID  
#define MAP_TILE_SOLID 6
#define MAP_TILE_ROPE 5
#define MAP_TILE_FALSE 46

// # -> 1   MAP_TILE_BRICK 
// $ -> 2   MAP_TILE_GOLD
// S -> 43  MAP_TILE_HLADDER
// H -> 4   MAP_TILE_LADDER
// 0 -> 44  MAP_TILE_GUARD
// & -> 45  MAP_TILE_RUNNER
// @ -> 6   MAP_TILE_SOLID
// - -> 5   MAP_TILE_ROPE
// X -> 46  MAP_TILE_FALSE

#endif // CONSTANTS_H