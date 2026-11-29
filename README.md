# The Last Train - Programming Fundamentals Project (Procedural, no structs)

CS-1002 semester project. A deterministic text game: rescue the passenger and the cat,
find clue digits 4-2-7, open the cabinet for the Train Key, repair Lift 2 and board the train.

## Build and run
```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train
./last_train            # run from the project root (relative paths ./data and ./out)
```
The `out/` folder must exist (it is in the repo). Start room: type `<floor> <room>` (any room is allowed) or `load`.

## Commands
`move <f> <r>`, `inspect`, `collect <item>`, `use <item>`, `unlock <code>`, `save`, `load`, `quit`, `help`.
Items can be typed as symbol or name: key pack toolkit fuse pass kit card carrier token trainkey.

## Rules chosen where the brief is open
* Start: Energy 100, Time 50. `MAX_TIME` is 100 (the cap, reachable with the Observation Token); `INITIAL_TIME` is 50. Rejected/invalid actions cost nothing.
* Consumables (Energy Pack, Toolkit, Observation Token) apply their bonus at once, never enter the inventory, and carry no extra pickup cost.
* Both Energy Packs sit in F1-R4 and are shown from the start; collecting removes only one.
* F1-R2/F1-R3 and F2-R2/F2-R3 have no walk-through link. Lift 1 joins {R2,R3} on floor 1 with {R2,R3} on floor 2.
* Locked door: Master Key just has to be in the inventory. Lift 2 works when Fuse is installed AND Lift Pass carried; otherwise each trip uses one of the 3 Emergency Card trips.
* Passenger: `use kit` in F4-R1. Cat: `use carrier` in F3-R3. Cabinet: `unlock 427` in F5-R1 (needs all 3 clues, found with `inspect`). Finish: `use trainkey` in F5-R2.
* Winning beats running out of resources on the very same action.
* Winnable starts (checked by a brute-force search): F4-R1, F4-R2, F5-R1, F5-R2, F5-R3, F5-R4. Every start on floors 1-3, plus F4-R3 and F4-R4, cannot win in 50 Time.

## Files
`include/` headers, `src/core/` code, `data/` building.txt, initial-state.txt and the 3 sample input files,
`out/` savegame.txt + game_summary.txt (sample run), `docs/` diagrams and screenshot.

Sample input files (player commands fed through standard input, first line = start room):
* `data/win_from_F4R1.txt` - starts in F4-R1 and wins the mission (VICTORY, score 480).
* `data/defeat_energy.txt` - starts in F4-R3 and keeps inspecting until a resource runs out (DEFEAT).
* `data/invalid_inputs.txt` - bad rooms, bad commands, rejected actions (cost nothing), then `save`, `load`, `quit`.

## Run a sample input and verify determinism
```bash
./last_train < data/win_from_F4R1.txt > run1.txt ; cp out/game_summary.txt summary1.txt
./last_train < data/win_from_F4R1.txt > run2.txt ; cp out/game_summary.txt summary2.txt
cmp run1.txt run2.txt && cmp summary1.txt summary2.txt && echo IDENTICAL
```
Identical input gives identical screen output, resources, score and summary every time.
(`cmp` prints nothing when the files match. You can delete run1/run2/summary1/summary2 afterwards.)

To regenerate the sample files in `out/`, run `invalid_inputs.txt` first (it writes savegame.txt), then `win_from_F4R1.txt` (it writes game_summary.txt).


Made by:
Khadijah Binte Imran 26i-0104
Ayesha Waqar 26i-0136