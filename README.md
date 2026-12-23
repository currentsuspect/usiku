# Usiku

A night racing game set in East Africa. Drive a rear-wheel-drive coupe that slides like a real car, on a keyboard,
through streets, highlands, desert and coast drawn in our own painted style. The name is a working title.

**Early, but it is a game.** Twelve kilometres of land to drive in, thirteen races against rivals who are driving real
cars too, money, a garage, and a night that goes on around you. See [DESIGN.md](DESIGN.md) for where it is going.

![On the grid downtown](docs/grid.jpg)

- **Jiji**, the city: avenues, towers, shops, neon, matatus, lorries, motorbikes and tuk-tuks that keep left and hoot
- **Mji Mkongwe**, a coral-stone town by the sea
- **Majani**, the tea highlands, and the road down the wall of the Rift
- **Jangwa and Chumvi**, desert and salt pan
- Rivers you can drive through, and tracks that go up a volcano

## Build
Linux, a C++20 compiler, CMake, Ninja, SDL3, FreeType and libsndfile.

    cmake -S . -B build -G Ninja -DUSIKU_NATIVE=ON
    cmake --build build
    ./build/usiku

Arrow keys or WASD to drive, space for the handbrake, M for the map, C for the camera, B to look back, R to be put back on the road, Enter at a pair of
violet flares to race or beside a rival who is out tonight, Esc for the menu.

T opens the car's radio: Left and Right turn the dial, Up and Down flick through the songs, and typing looks for one.
While driving, . is the next song, , the one before, [ and ] the stations, - and = the volume. The game comes without
songs for now: put your own in `~/.local/share/Usiku/Usiku/radio`, where each folder is a station. See [docs/RADIO.md](docs/RADIO.md).

F gets out of the car, talks, picks things up and gets back in. On foot: WASD to walk, a tap of Shift to run, arrows or the mouse to
look, Space to jump. J strikes or fires, L kicks, K guards or aims, K with Space dodges, Shift with J charges, R reloads,
1 to 3 choose what is in your hands. People with a mark over them have work for you.

    ctest --test-dir build        # drives, crashes, races and measures without a window

## It has to run on your PC
The game is built and measured on a 2013 laptop with integrated graphics (Intel HD 4000), aiming for 60 pictures a
second there. The picture gets a little less sharp when frames come late, and sharp again when they do not, while words and the map stay sharp.
If it is slow on yours, that is a bug: open an issue with your graphics card's name.

## Licence
The code is [GPL-3.0](LICENSE). The Archivo typeface is under the [Open Font License](assets/OFL.txt).
The Aestra mark in `assets/aestra-mark.svg` belongs to Aestra Studios and is not under the GPL; replace it in your own
versions. `libs/aestra-sound` is shared with the Aestra music software by the same author.
