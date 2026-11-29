# The Locker Heist (CL1004 OOP Project)

Console detective game in C++. Visit 7 locations (Word 1) and interview 8 people (Word 2),
place the letters on the scrabble board, solve both words, then accuse the culprit.

Team: Tauheed, Zarwa and Rameesha

## Build and run
- Visual Studio: new empty C++ console project, add `heist.h`, `heist.cpp`, `main.cpp`.
  Put all `.txt` files in the project folder (next to the .cpp files). The game also looks up to 3 folders above the exe, so it works from Debug/x64 too.
- g++: `g++ -std=c++11 -o heist main.cpp heist.cpp` then `./heist` from this folder.

## Files
`heist.h` (declarations) | `heist.cpp` (definitions) | `main.cpp` (driver, catches all exceptions)
`clue.txt`, `locations.txt`, `characters.txt`, `rules.txt`, `about.txt`, `scoreBoard.txt`

## Deviations from the manual (with reason)
- characters.txt has 8 data lines (victim + 7 suspects), because the victim also gives a letter for Word 2.
- scoreBoard.txt is in the main folder instead of a `leader/` folder (portable, no folder creation needed).
- Each data file has one header row which the code skips.
- DynamicArray<T> is used directly; the old raw DMA code is not kept except a comment in Cottage.
- Only iostream, string and fstream are included (no cstdlib/ctime/windows.h). So: own toInt(), own random number generator (seeded from a heap address and the typed name/date), and the player types today's date for the leader board.
- ANSI colours are used for the console graphics; at start the game asks if colours show correctly and switches them off if not.
- Rules: locked interview = wrong step (-5), wrong accusation (-5), wrong word (-10).
  Accusing needs both words solved first.

## Known limitations
- Only one culprit scenario per game, picked randomly from the 7 suspects.
- Single player, console only.
- Names in characters.txt cannot contain the `|` character.
