# Chocolate Doom Port for My32Blit_C

This repository contains a C-API port of **Chocolate Doom** optimized for the 32Blit console, using the lightweight `My32Blit_C` SDK.

---

## 🎮 Game Controls

The controls are mapped to the 32Blit console buttons as follows:

* **Analog Joystick**: Move Forward / Backward, Turn Left / Right.
* **DPAD Left / Right**: Strafe (slide) Left / Right.
* **DPAD Up / Down**: Walk Forward / Backward.
* **Button A**: Fire active weapon.
* **Button B**: Use (open doors, pull switches).
* **Button X**: Next weapon.
* **Button Y**: Previous weapon.
* **HOME / MENU**: Toggle Auto-Map / Menu overlay.

---

## 📂 File System Setup

Doom requires the original game data (WAD files) to run:

1. Create a directory named **`doom`** on the root of your SD card.
2. Copy your Doom WAD file into this folder:
   - For Shareware Doom: name it **`doom1.wad`**.
   - For Ultimate Doom: name it **`doom.wad`**.
   - For Doom II: name it **`doom2.wad`**.
3. Place the SD card in your 32Blit console and boot the launcher.

For details on the port's internal design, refer to the **[Port Architecture Guide](file:///h:/ProgrammingWorkspaces/Programming_32Blit/32Blit_Workspace_C/My32Blit_C_Doom/docs/doom_port.md)**.

---

## 🛠️ Compiling

To build the game package:

### 1. Configure the Build System
Run CMake using the GCC ARM toolchain:
```powershell
mkdir build
cd build
cmake .. -GNinja -DCMAKE_TOOLCHAIN_FILE="../../My32Blit_C/cmake/toolchains/gcc-arm-none-eabi.cmake"
```

### 2. Compile
Compile the binary using Ninja:
```powershell
ninja
```

This outputs **`doom.blit`** in the `build/` directory. Copy this file onto your console's SD card under `/games` to run it!
