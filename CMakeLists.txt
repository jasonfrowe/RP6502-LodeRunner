cmake_minimum_required(VERSION 3.28)

include(${CMAKE_CURRENT_LIST_DIR}/tools/rp6502.cmake)

project(LodeRunner C CXX ASM)

add_compile_options(-g -gdwarf-4) # for rp6502-emu source-level debug

add_executable(LodeRunner)

rp6502_asset(LodeRunner help src/help.txt)
# XRAM Assets
rp6502_asset(LodeRunner 0x10000 images/player_4bpp.bin)
rp6502_asset(LodeRunner 0x11400 images/maptiles_4bpp.bin)
rp6502_asset(LodeRunner 0x12B80 maps/default.bin)
rp6502_asset(LodeRunner 0x12D5C images/texttiles_4bpp.bin)

# Pack concatenated level maps to ROM
rp6502_asset(LodeRunner maps maps/maps.bin)

# Music assets
rp6502_asset(LodeRunner loderun Music/LODERUN.BIN)
rp6502_asset(LodeRunner loderun2 Music/LODERUN2.BIN)
rp6502_asset(LodeRunner loderun3 Music/LODERUN3.BIN)
rp6502_asset(LodeRunner loderun4 Music/LODERUN4.BIN)
rp6502_asset(LodeRunner loderun5 Music/LODERUN5.BIN)

rp6502_executable(LodeRunner 
    DATA file 
    RESET file
)

rp6502_web(LodeRunner)

# For size, at link time too: with LTO that is where the code is generated.
target_compile_options(LodeRunner PRIVATE -Os)
target_link_options(LodeRunner PRIVATE -Os)

target_sources(LodeRunner PRIVATE
    src/main.c
    src/menus.c
    src/sprite_mode_5.c
    src/input.c
    src/tile_mode_2.c
    src/player.c
    src/opl.c
    src/sound.c
)
