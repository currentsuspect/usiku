# How we work

This is meant to be worked on for years. The rules are few so that they are kept.

1. **One branch ships: `main`.** It always builds, passes and can be released. There is no develop branch.
2. **Work on a short branch, open a PR, merge when it is green.** Days, not weeks. Squash, so each change is one line of history.
3. **One change, one reason.** Say what it is for, and how you know it works.
4. **Every bug gets a test that failed first,** when a test can reach it. Never weaken a test to get a change in.
5. **Speed is a feature.** 16.7 ms a picture on Intel HD 4000 at 1366x768. A PR that touches drawing gives the numbers
   before and after (`./build/usiku --bench 10 --paced`; without `--paced` it runs flat out, and a
   card that keeps saving power in between makes those numbers jump). Slower needs a reason, and usually a setting.
6. **The simulation never touches graphics.** `src/core`, `src/world`, `src/sim` and `src/audio` build and are tested
   without a window. `src/render` and `src/app` may use them, never the other way round.
7. **The audio thread never waits:** no allocation, no locks, no files in the sound callback.
8. **Files stay small** (800 lines, checked). Older bigger ones may only shrink.
9. **`clang-format` decides how code looks.**
10. **Our own art, sound and names.** Nothing copied from other games, no real car brands. Say where every asset came from.

Shared sound blocks live in `libs/aestra-sound`. A change that alters how a block sounds is a new version, never a
silent edit.
