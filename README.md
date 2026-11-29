# The Last Train

CS-1002 Programming Fundamentals (AI & DS) - Semester Project

Group: i260150, i260040

The Last Train is a deterministic text-based rescue game written in C++ (no classes).
The player explores a 5-floor building with 20 rooms, rescues an injured passenger and a cat,
finds the clue digits for the cabinet code (427), gets the Train Key and prepares the train
before Energy or Time reaches 0.

## Project structure

| Folder | Contents |
|--------|----------|
| `include/` | Header files (config.h, state.h, level.h, simulator.h, physics.h, switches.h, logger.h, util.h, viewer_iface.h) |
| `src/core/` | Source files (main_core.cpp, level.cpp, simulator.cpp, physics.cpp, switches.cpp, logger.cpp, util.cpp, viewer_iface_core.cpp) |
| `data/` | building.txt (map), initial-state.txt (start values), test_input1.txt (sample commands) |
| `out/` | savegame.txt and game_summary.txt are written here (sample run included) |
| `docs/` | Project_Diagram.jpg, Flowchart.png, ConsoleUI.png |

## Build

Run this from the project folder:

```
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
```

It compiles with no warnings.

## Run

Play by hand:

```
./last_train
```

The game asks if you want to load a saved game (`y` or `n`). For a new game, type a starting
floor and room, for example `4 2`.

Run the sample winning game (no typing needed):

```
./last_train < data/test_input1.txt
```

It ends with `MISSION COMPLETE` and a final score of 480, and writes `out/game_summary.txt`.

## Commands

| Command | What it does |
|---------|--------------|
| `move <floor> <room>` | Move to a connected room, example `move 1 2` |
| `inspect` | Search the room (clue digits are found here) |
| `collect <symbol>` | Pick up an item, example `collect <` |
| `use <symbol>` | Use an item, example `use %` |
| `unlock <code>` | Open the cabinet in F5-R1, example `unlock 427` |
| `room` | Show the items in the current room |
| `map` | Show the building |
| `objectives` | Show the objective checklist |
| `save` | Save to `out/savegame.txt` |
| `quit` | Save and leave |
| `help` | Show the commands |

## Verify deterministic output

Run the same commands twice and compare the two summaries:

```
./last_train < data/test_input1.txt > /dev/null
cp out/game_summary.txt out/run1_summary.txt
./last_train < data/test_input1.txt > /dev/null
cp out/game_summary.txt out/run2_summary.txt
diff out/run1_summary.txt out/run2_summary.txt
echo $?
```

If `diff` prints nothing and `echo $?` prints `0`, both runs are identical (same score,
same Energy and Time left, same objectives).

## Save and load

Type `save` during the game. The next time you start, answer `y` to "Load saved game?" and
the game continues from `out/savegame.txt`. If the file is missing or damaged, a new game starts.

## Memory safety

The program uses fixed-size arrays only (no `new` or `delete`), so it has no memory leaks.
Array indexes, file reads and user input are checked before they are used.

## AI assistance

Parts of this project were written with AI assistance (Claude by Anthropic), with the
instructor's permission. We reviewed the code and can explain it.