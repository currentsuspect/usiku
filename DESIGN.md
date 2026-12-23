# Usiku (working title)

"Night" in Swahili. A night racing game in plain C++ for one modest laptop, meant to be worth months of evenings.

## Decided with the owner, 23 December 2026
- **Place:** a made-up East Africa. Rain-soaked neon city with matatu art, tea-country hairpins, a Rift escarpment, salt
  flats, an old coastal town. Five regions, each opened by beating its crew.
- **Handling:** easy to drift, real weight, close to a simulator.
- **Controls:** keyboard first. There is no gamepad.
- **Look:** animated and illustrated, not photoreal, and not raw low-poly either. "Really detailed beautiful art", and
  frame-saving. In practice: strong silhouettes with smooth, crafted shapes; a small palette per region; light painted in
  a few clean steps with coloured shadows; detail drawn into the shape and colour (panel lines, matatu art, signs, leaf
  clumps), not into expensive effects; far things simplify into flat layers, like a painted backdrop.
- **Ours, not a copy:** no real car brands, no recordings, no bought assets. Cars, land and sound are made in code.
- **Shared with Aestra:** the sound blocks live in `libs/aestra-sound`, which belongs to neither project. Aestra One
  gets built on them after the 0.9 beta. Each project pins a version, so work on the car never changes a saved song.
  UI foundations (text, shapes, colour maths, motion, basic controls) can be shared the same way; the look of the
  driving display is the game's own. Nothing changes in Aestra before the beta is out.

## Owner's direction, second round (23 December, night)
- Hand-drawn effects over real driving, cars covered in graffiti art. "The city feels like Japan, but it's just places in East
  Africa." Dense, layered, neon, signs over signs; our places, our words, our patterns.
- "The map is huge, really huge, and filled with really good-quality buildings. Sometimes you can find yourself in a desert,
  and sometimes in a river, depending on where you're going and how you go."
- "We want the map alive. Serious aliveness." Traffic, people, animals, weather, sound.
- Races that make sense, rivals, collisions, minimap, main menu. Our logo opens the game and is the loading screen.
- The live map is "kind of invisible but there".

## The loop
Day: races for money. Night: reputation, which you carry and only keep if you get home before sunrise. "One more, or go
home?" Police heat rises with it. About twelve cars, upgraded part by part, wrecks to find and restore, hidden roads,
your own ghost on every route, new events, weather and rivals each night.

## Order of work
1. **Feel** (here): one car, one plain road, live engine sound. If twenty minutes isn't fun with no rewards, fix that first.
2. **Beauty:** one finished car on 2 km of finished city, steady 60. The hardest risk is beautiful cars made in code.
3. **Loop:** day, night, police, garage, saving.
4. **World:** regions, crews, more cars.

## How the driving works
- `src/sim/car.cpp` simulates at 400 steps a second: springs and anti-roll bars, tyres that wind up before they grip, engine,
  clutch, gearbox, limited-slip differential, anti-lock brakes. No hidden forces push the car around.
- `Hands` (same file) is all the keyboard help. A steering key asks for front-tyre slip and a turn rate, not a wheel angle.
  Holding the key holds a slide; letting go straightens the car.
- Run `build/drive` after any change to the car. It drives with on/off keys and prints what a tester would write down.
  `-v 0` prints a lap second by second. It caught the car rolling over (centre of mass too high) and locked rear wheels
  on downshifts.
- `build/listen out.wav` renders the sound of a scripted drive. `build/usiku --shot f.ppm 6 --demo` takes a picture and
  `--bench 9` times frames, both without a window when `SDL_VIDEODRIVER=offscreen`.

## How the land gets on screen
- `World` (no graphics) knows heights, roads, water and where everything stands. `buildTile` turns one 140 m square of it
  into shapes on a worker thread. `Tiles` keeps full squares near the car, simpler ones to 700 m, and the whole horizon.
- Building fronts are painted in code into one texture with layers. Window glass is marked in the paint, so any window can
  be lit.
- `Canvas` draws the picture smaller than the screen when frames come late and the card is the reason. Text and map are
  drawn after, at full sharpness.
- `Loose` is what stands about and moves when hit: stalls, chairs, bins, parked cars. It is laid out from the square's
  own number, so a street is the same each time you come back, and only squares near the player exist. `Dodge` gets
  passers-by out of the way of cars. `--foot spill` drives through a stall.
- `Tapes` are 24 hidden radio cassettes. The radio crackles within 170 m, the map gets a circle at 130 m or when
  somebody you worked for tells you, and `tape_check` proves each can be walked to. When the land changes it names a
  better place. `--foot tape:kona` stands beside one, `held:kona` picks it up.
- What is on the tapes is made here too. Each song is a program in `tapes/`, played once when the game is built
  (`build/tapes/<id>.flac`); `tapes/band.hpp` holds the players. A finished recording in `assets/tapes/<id>.flac` is
  taken before the sketch. Found tapes are the station *Tapes*. `TapeDeck` puts the first one in on the first night:
  `Radio::lone` plays one song and nothing after it, and `Night::left` ends the drive when the song has ended. No
  arrow, no mission, hardly any traffic. `--foot deck`, `deck:car` and `deck:in` show it.
- `Radio` plays songs from a folder, or from a program on the other side of a pipe (docs/RADIO.md). It unpacks them on a
  thread of its own into `Deck`, which the audio thread empties without waiting, and `Cabin` makes them sound like a car
  radio from where you are. The song leads: at its usual setting it is louder than
  the car flat out, and shop radios fall silent while yours is on (`radio_check` holds both). `Moments` says when
  something begins, and `Radio::hit` puts a drop there, on the real clock. `player_check` runs all of it against a pretend program. `--page radio` and `--page air` show it.
- Downtown, more than half of the land in view stands behind something. `Tiles::draw` asks the card about a few boxes
  round each piece (`cut` in pieces.hpp) and draws what is hidden only if that turns out to be wrong, in the same
  picture. Near land and the car are drawn once for depth alone, so that each point is coloured once. `PARTS=1` with
  `--bench` prints what each part of the picture costs.
- `Police` know only what they have seen. A patrol needs you in sight, buildings and hills hide you, backup drives to
  where you were last seen, and a chase ends when nobody has seen you for long enough. Their cars use the same `Car`.
  `--wanted 3` starts with them after you, `--patrol` watches one of them.
- `Weather` turns the day (48 minutes: 26 of night, 10 of full light) and brings the rain. One set of numbers feeds the
  tyres, the sound, the sky, the lamps and whoever opens an umbrella. `--hour 11 --rain 1` starts anywhere in it.
- `Game` runs an evening without graphics. `race_check` puts a computer driver in the player's seat for every event, so a
  race that cannot be finished never ships.

## Budget
HD Graphics 4000, two cores, 1366x768, 60 frames a second: 16.7 ms a frame.

## The standard
Usiku is built like a commercial open-world game with an identity of its own: East Africa at night, drawn by hand.
- **A place, not a set of roads.** Districts that differ, surfaces with history, weather, a day that turns, people with
  something to do. Hidden spots, short cuts and views that reward driving about with no job at all.
- **Everything touches everything.** Driving, exploring, building the car, reputation, jobs, rivals, the police and money
  feed each other. There is always something to do and never one fixed order.
- **Screens are designed, not merely working.** One hierarchy, one set of letters, spacing and colours, icons drawn for this
  game, movement that means something, an answer to every important action, nothing that is only decoration.
- **Depth before count.** Before adding anything: how does it look and feel, how is it found, what does it answer back, does
  it belong here, and is it a reason to keep playing?
- **All of it at 60** on the machine described below.


## The city has a life of its own

The city does not exist to hand out missions. It goes on without you, and what you do changes your place in it. You start as nobody with one tired car. You end as somebody the streets have an opinion about.

The loop: look around, find a chance, earn money or a name, draw attention, look after what you have.

Four rules hold it together:

- **Three names, kept apart.** What racers think of you, how hard the police look for you, and which crews want you gone. Gaining one never quietly pays off another.
- **Every car is something you own.** It has a condition, wear, damage and a history, and people can recognise it. It can be bought, won, stolen or lost.
- **Failing opens a door.** There is always a way back: a lift, a loan, a favour owed. Losing a car starts a story and never ends the game.
- **One record of what happened.** A race won, a car wrecked, a policeman lost: each is written down once, and everybody who cares reads the same record. Nothing talks to anything else directly.

### In this order

Each step is a whole game before the next one starts.

1. **Cars you own.** Condition, damage you can see and feel, wear, repairs, money, and the record of events.
2. **Street names.** Races found in the city, rivals who remember.
3. **Police heat.** It builds from what was seen, and sticks to a car as well as to you. Lie low, change cars, change plates.
4. **People and crews.** Leaders, members, ground of their own, opinions of each other and of you.
5. **Work and trouble.** Jobs and chance meetings that come out of all of the above, by day and by night.
6. **A crew of your own.** Ground to win and to hold.
7. **Other players.** Last, and only once the city stands up without them.
