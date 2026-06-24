# Chocolate Doom Port Architecture

This document describes the design constraints, memory layouts, video mapping, and audio synthesis subsystems of the `My32Blit_C_Doom` port.

---

## 1. Split Initialization State Machine

Doom's initialization process (`R_Init`, `P_Init`, loading textures, generating BSP nodes) involves heavy data parsing and table construction. On the STM32H750 clocked at 480MHz, running this in a single contiguous block takes **3 to 4 seconds**.

* **The Problem**: A standard blocked initialization freezes display flips and USB CDC tick tasks. This triggers system watchdogs, breaks USB serial connections, and makes the console appear dead during boot.
* **The Solution**: The port splits initialization across multiple frames inside [game.c](file:///h:/ProgrammingWorkspaces/Programming_32Blit/32Blit_Workspace_C/My32Blit_C_Doom/game.c):
  1. `init()` sets screen parameters and exits immediately.
  2. The game loop waits for the display controllers to sync.
  3. `D_DoomMain()` executes stages iteratively. Every sub-initializer yields back to the app scheduler, ensuring display flips keep executing and USB COM ports stay responsive.
  4. Once `done_init` becomes true, the update loop transitions to running the active game tick (`TryRunTics()`).

---

## 2. Video Pipeline

Doom was originally designed for VGA screens at a resolution of **320x200** with an 8-bit palette. The 32Blit screen operates at **320x240**.

* **Resolution Padding**: The engine renders to a `320x200` surface. To output to the `320x240` display, the video driver [i_video.c](file:///h:/ProgrammingWorkspaces/Programming_32Blit/32Blit_Workspace_C/My32Blit_C_Doom/src/i_video.c) pads the output:
  * Adds **20 blank scanlines** at the top of the display.
  * Draws the `320x200` frame buffer.
  * Adds **20 blank scanlines** at the bottom of the display.
* **Format Conversion**: Uses the SDK's `BLIT_SCREEN_MODE_HIRES_PALETTE` mode. The 8-bit VGA index values are written directly to the back buffer, and the Doom palette colors are loaded into the hardware CLUT (Color Look-Up Table) via `blit_set_screen_palette()`.

---

## 3. Audio & Music Subsystem

Doom's audio comprises digital sound effects and MIDI music:

### 3.1 Digital Sound Effects
* Handled in [sound.c](file:///h:/ProgrammingWorkspaces/Programming_32Blit/32Blit_Workspace_C/My32Blit_C_Doom/sound.c).
* Reads raw PCM sound files (`DS*` lumps) from the active WAD file.
* Maps active sound effects onto the SDK's mixer channels (`blit_channels[1]` through `blit_channels[7]`).
* Adjusts channel frequency and stereo panning dynamically based on the distance and angle between the player and the sound source.

### 3.2 OPL FM Music Synthesizer
* Music is rendered using a software emulation of the Yamaha YM3812 OPL2 chip (DBOPL synthesizer library).
* The OPL emulator generates 16-bit, 44.1kHz audio samples by emulating FM synthesis channels in real-time.
* These samples are mixed directly into `blit_channels[0]` for background playback.

---

## 4. WAD File Loading & Memory Limits

* **FS Integration**: The engine looks for `doom1.wad` (Shareware Doom) or `doom.wad` (Ultimate Doom) in the `/doom/` directory on the FAT32 SD card. File handles are read through the standard SDK file wrapper (`blit_file_open()`).
* **Zone Memory Allocator**: Doom manages dynamic memory internally using its own zone allocator (`z_zone.c`). On the STM32H750, the zone is restricted to **1.5 MB** to fit completely within the AXI SRAM heap space alongside the firmware libraries, preventing heap exhaustion or bus access violations.
