# Lode Runner for the Picocomputer 6502 (RP6502)

An optimized port of the classic arcade platformer *Lode Runner* to the Picocomputer 6502 hardware platform. This port features the original 23Hz engine logic, smooth 60Hz visual interpolations, beautiful retro graphics, and full OPL2 FM synthesis audio integration.

<!-- rp6502
preset: llvm-mos/Release
publish: LodeRunner.zip
frames: 120
-->
[![Lode Runner Gameplay](ScreenShots/LodeRunner.gif)](https://jasonfrowe.github.io/RP6502-LodeRunner/LodeRunner/)

▶ **[Play it in your browser](https://jasonfrowe.github.io/RP6502-LodeRunner/LodeRunner/)**

---

## Features
- **Accurate Physics & AI**: Leverages classic *Lode Runner* movement rules, guard trapping, and level progression rules.
- **OPL2 Audio Integration**:
  - Background music (BGM) playback on the title screen utilizing raw YM3812 registers from `LODERUN.BIN`.
  - Sound effects (SFX) routed to channels 5, 6, 7, and 8 for digging, falling, guard trapping, gold acquisition, dying, and winning.
  - Active voice management preventing hanging notes during game pauses, deaths, or level loads.
- **Intuitive Inputs**: Native gamepad support and overhauled, ergonomically comfortable keyboard controls.
- **Quality-of-Life Safeguard (Stuck Guards)**: Automatically handles gold held by guards trapped in permanent pits. If a guard carrying gold remains stuck in the same tile for 10 seconds, the safeguard removes/destroys the gold rather than depositing it onto the playfield (preventing situations where players could get caught trying to retrieve it). The level's win condition adjusts dynamically, triggering the hidden exit ladders if no other gold remains. It is off until you turn it on in the options.

---

## How to Play

### Keyboard Controls
| Action | Key |
| :--- | :--- |
| **Move Up / Climb** | `Up Arrow` |
| **Move Down / Fall** | `Down Arrow` |
| **Move Left** | `Left Arrow` |
| **Move Right** | `Right Arrow` |
| **Dig Left** | `Z` |
| **Dig Right** | `X` |
| **Pause** | `P`, `Esc`, or `Enter` |

### Gamepad Controls
| Action | Button |
| :--- | :--- |
| **Movement** | `D-Pad` or `Left Analog Stick` |
| **Dig Left** | `X Button` (GP_BTN_X) |
| **Dig Right** | `A Button` (GP_BTN_A) |
| **Pause** | `Start Button` (GP_BTN_START) |

Restarting the level is in the pause menu, and costs a life.

### Menus
Everything can be reached with the gamepad: choose with the D-pad or stick, `A` selects, and `B` goes back (keyboard: the arrows, `Space` or `Enter`, and `Esc`).
- **Title**: `PLAY`, `OPTIONS` and `CONTROLS`. Started from a launcher, such as the [Arcade](https://github.com/jasonfrowe/RP6502_Arcade), also `QUIT`, which goes back to it.
- **Options**: the level and the lives to start with, and the gold safeguard. Hold left or right to go through the 150 levels faster.
- **Pause**: `RESUME` (also `Start`, `B` or `Esc`), `RESTART LEVEL` and `TITLE SCREEN`.

The best score is under the title, and kept in `LODERUN.DAT`. It counts games from level 1 with 5 lives.

---

## Building and Running

### Prerequisites
1. **LLVM-MOS SDK**: A recent one, installed as in the [Picocomputer SDK guide](https://picocomputer.github.io/sdk.html#installing-the-prerequisites).
2. **CMake (version 3.28+)**.
3. **Python 3**: For asset processing scripts, with a virtual environment configured.

### Setting Up Python Dependencies
In the root directory, create a virtual environment and install the required dependencies (used by graphics and audio tools):
```bash
python3 -m venv .venv
source .venv/bin/activate
pip install pillow mido numpy
```

### Compiling the Project
To compile the asset files and build the target `.rp6502` executable:

1. **Configure CMake**:
   ```bash
   cmake --preset llvm-mos/Release
   ```
2. **Build**:
   ```bash
   cmake --build --preset llvm-mos/Release
   ```
This will compile all C source files and assemble the assets into `build/llvm-mos/release/LodeRunner/LodeRunner.rp6502`.

### Running on the Picocomputer
Upload and run the ROM on your hardware, or play it in the emulator:
```bash
python3 tools/rp6502.py run build/llvm-mos/release/LodeRunner/LodeRunner.rp6502
build/llvm-mos/release/LodeRunner/rp6502-emu build/llvm-mos/release/LodeRunner/LodeRunner.rp6502
```

---

## Development Utilities

### Graphics Asset Conversion
To regenerate the 4bpp sprite files and header palettes from standard PNG spritesheets:
```bash
python tools/convert_sprite.py --bpp 4 --mode tile --extract-palette graphics/player.png
```

### Level Map Packaging
To package and concatenate the binary levels file from the `/maps` directory:
```bash
python tools/convert_levels.py
```

### MIDI to OPL2 Synth Audio Converter
To convert standard MIDI soundtracks into the timing-accurate `.BIN` register write streams for the OPL2 chip:
```bash
./.venv/bin/python tools/midi_to_opl.py <input.mid> <output.bin>
```
