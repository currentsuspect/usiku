# Usiku

A night racing game set in East Africa. Drive a rear-wheel-drive coupe that slides like a real car, on a keyboard,
through streets, highlands, desert and coast drawn in our own painted style. The name is a working title.

**Early.** You can drive; there is no career yet. See [DESIGN.md](DESIGN.md) for where it is going.

![First drive](first-drive.png)

## Build
Linux, a C++20 compiler, CMake, Ninja, SDL3 and FreeType.

    cmake -S . -B build -G Ninja -DUSIKU_NATIVE=ON
    cmake --build build
    ./build/usiku

Arrow keys or WASD to drive, space for the handbrake, C for the camera, R to reset.

## It has to run on your PC
The game is built and measured on a 2013 laptop with integrated graphics (Intel HD 4000), aiming for 60 pictures a
second there. If it is slow on yours, that is a bug: open an issue with your graphics card's name.

## Licence
The code is [GPL-3.0](LICENSE). The Archivo typeface is under the [Open Font License](assets/OFL.txt).
`libs/aestra-sound` is shared with the Aestra music software by the same author.
