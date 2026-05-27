# TFT-TD Raylib Edition (Windows)

Quick steps to build and run this project on Windows (PowerShell / pwsh). The project uses raylib; prebuilt libraries and DLL are included in `lib/` and assets are in `assets/`.

Important: I modified `GameEngine.h` to include `TftGame.h` instead of a missing `Manager.h` so the code compiles with the provided `TftGame.h`.

Recommended: Use MSYS2/MinGW (easiest with the provided `libraylib.a` and `raylib.dll`).

1) Install MSYS2 (https://www.msys2.org/) and open the "MSYS2 MinGW 64-bit" shell.

2) Update and install toolchain (inside MSYS2 shell):

```powershell
# update MSYS2 (may require restarting the shell as instructed by MSYS2)
pacman -Syu
pacman -S --needed mingw-w64-x86_64-toolchain
```

3) In PowerShell (or the MSYS2 MinGW shell) navigate to the project folder and compile:

```powershell
cd 'D:\ForFun (1)'
# Option A: link with the static libraylib.a
g++ -std=c++17 -Wall -I"D:\ForFun (1)\include" -L"D:\ForFun (1)\lib" source\Main.cpp -o TftGame.exe -lraylib -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32 -lws2_32 -static-libgcc -static-libstdc++

# Option B: if you prefer to explicitly pass the library file
g++ -std=c++17 -Wall -I"D:\ForFun (1)\include" "D:\ForFun (1)\lib\libraylib.a" source\Main.cpp -o TftGame.exe -lopengl32 -lgdi32 -lwinmm -luser32 -lshell32 -lws2_32
```

4) If the build succeeds and you used the dynamic `raylib.dll`, copy the DLL next to the exe before running (not needed for a fully static link):

```powershell
Copy-Item 'D:\ForFun (1)\lib\raylib.dll' -Destination .\TftGame.exe -Force -ErrorAction SilentlyContinue
# Or just copy to the folder
Copy-Item 'D:\ForFun (1)\lib\raylib.dll' -Destination . -Force
```

5) Run the game:

```powershell
.\TftGame.exe
```

Troubleshooting / notes

- "g++ not recognized": install MSYS2/MinGW or add a GCC toolchain to PATH. I attempted to run `g++` and it wasn't available in the environment I used.
- If you get unresolved symbols for raylib when linking with MSVC/Visual Studio, use MinGW or build raylib for MSVC (MSVC requires .lib import libraries).
- Editor/IntelliSense warnings about system headers (e.g., stdarg.h) are VS Code configuration issues — configure your includePath to a valid compiler toolchain for proper squiggles; they don't prevent building with g++.
- If linking fails complaining about -lraylib, try linking the archive file directly (see Option B above).

Files changed by me:
- `GameEngine.h` — replaced `#include "Manager.h"` with `#include "TftGame.h"` (the repo has `TftGame.h` that defines `ShopManager`/`TraitManager`).

If you want, I can:
- Try compiling here if you install MSYS2/g++ in this environment, or
- Produce a small Visual Studio project file (vcxproj) with instructions for building using MSVC (requires raylib built for MSVC).

Tell me which toolchain you prefer and I will give step-by-step commands or generate project files for it.