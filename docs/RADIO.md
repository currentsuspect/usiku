# The car's radio
Two things can put songs on it. Neither is part of the game, and the game never sends a song anywhere.

## A folder of your own
`~/.local/share/Usiku/Usiku/radio`. A folder inside it is a station, with everything below it; songs lying loose are the
station "My songs". FLAC, MP3, Ogg, Opus, WAV and AIFF. `Somebody - Something.flac` is understood as who and what.

## A program
If `usiku-radio` is in `~/.local/bin`, or `USIKU_RADIO` names a program, the game starts it and talks to it over its
standard input and output. One line is one message, its words are set apart by tabs, the text is UTF-8. The program owns
everything that is its own business: accounts, networks, taste, what is stored where. It hands over paths to files.

It introduces itself first:

    hello    1    <name>
    station  <id>    <name>    <how many songs>
    song     <id>    <title>    <artist>    <album>    <milliseconds>    <where it hits: milliseconds, commas between>
    ready

The game then says, whenever it likes:

    next     <station id>                             choose a song for this station
    play     <song id>                                somebody asked for this one
    hit      <station id>                             a song that hits somewhere, to keep for a moment that needs one
    heard    <station id>    <song id>    <milliseconds>    how long it was listened to; no answer
    bye

And is answered, in any order:

    next     <station id>    <song id>    <path>      the file is there, whole
    play     <song id>    <path>
    hit      <station id>    <song id>    <path>
    sorry    <next, play or hit>    <id>    <why>

A program should leave when its input ends. After a sorry the game waits some seconds before it asks that station again.
Songs that will not play are passed over.

## When it hits
A race, or a duel with a rival, begins on the beat: the drop lands on go. Three seconds after the first siren of a chase
it does too, at most once in four minutes, and not when the song is about to do it by itself. The game stays with the
song that plays when that has a drop ahead, and otherwise takes the one it kept. Without either the music is left alone.
Songs from a folder have no drops yet, because nobody has said where they are.
