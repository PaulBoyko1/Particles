# Particles

A C++17/SFML 2 particle simulator. Left-click to spawn particles; Space pauses/resumes motion, C clears the scene, and Escape or close the window exits. You can add particles while paused to inspect their shapes. A burst creates up to five particles, with a 2,000-live-particle limit to bound scene resource use. Expiration frees capacity for later bursts.

## Build on Linux

Install your distribution's SFML 2 development package (e.g. `libsfml-dev` on Ubuntu), then:

```sh
make
make check
./program
```

Run `xvfb-run -a make check-render` for the graphical geometry regression on a headless Linux machine.

## Build on Windows

Install Visual Studio 2022 with Desktop development with C++, and CMake. Download and extract the official [SFML 2.6.2 Visual C++ 17 (2022) 64-bit SDK](https://github.com/SFML/SFML/releases/download/2.6.2/SFML-2.6.2-windows-vc17-64-bit.zip).

From PowerShell in the repository folder, replace the example path with your extracted SDK:

```powershell
cmake -S . -B build -A x64 "-DSFML_DIR=C:/Libraries/SFML-2.6.2/lib/cmake/SFML"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
.\build\Release\program.exe
```

The CMake build copies the needed SFML runtime DLLs beside the executables. The graphical tests need a desktop session (or a virtual X display on Linux).

The application targets 60 frames per second to avoid an unrestricted render loop. For an automated, bounded run, pass `--frames 90`; it exits after those frames and prints the measured elapsed time.

Use `--frames 30 --particles 125` to exercise a populated scene rather than an empty loop. Startup bursts are spread across the window, and bounded runs report peak submitted scene vertices. `--particles` accepts 0–2,000 and can also seed an interactive run. Timing depends on the actual machine.

Pass `--seed 42` to reproduce the random burst geometry and velocities. The generator uses a fixed 32-bit engine and explicit mappings across platforms; frame timing and rendered pixels can still vary by machine. The default seed is 1.
