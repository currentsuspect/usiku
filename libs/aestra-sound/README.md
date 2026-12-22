# aestra-sound

Small sound building blocks shared by the racing game (Usiku) and, after the 0.9 beta, Aestra One.
Header only, C++20, no dependencies, nothing allocates after `prepare`-style calls, safe on an audio thread.

Rules
- It belongs to neither project. Nothing here knows about cars or about the DAW.
- Each project pins a version. A change that alters how an existing block sounds gets a new version, never a silent
  edit: a saved song must sound the same next year.
- A block is added when one of the two projects needs it.
