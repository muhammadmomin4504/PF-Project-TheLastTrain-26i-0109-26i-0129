# THE LAST TRAIN

## Programming Fundamentals Semester Project

**Course:** CS-1002 — Programming Fundamentals (AI & DS)

## Group Members

| Name | Roll Number |
|---|---|
| Momin | 26i-0109 |
| Subhan | 26i-0129 |

## Project Overview

The Last Train is a deterministic, console-based rescue and exploration game developed in C++. The player navigates a five-floor building containing twenty rooms while managing limited energy and time.

## Game Objectives

- Collect the Master Key.
- Discover the three cabinet clues.
- Unlock the cabinet using code 427.
- Collect the Train Key.
- Install the Fuse and restore Lift 2.
- Collect the Lift Pass.
- Rescue the injured passenger.
- Secure the stranded cat.
- Prepare and board the last train.

The maximum achievable score is 520 points.

## Programming Concepts Used

- Primitive data types
- Conditional statements and loops
- Modular functions
- One-dimensional and multidimensional arrays
- Character arrays
- Pointers and reference variables
- Dynamic memory allocation and deallocation
- File handling
- Input validation

The project follows procedural programming without user-defined classes or structs.

## System Architecture

| Module | Responsibility |
|---|---|
| main_core.cpp | Initializes the game state |
| level.cpp | Map parsing and reachability validation |
| physics.cpp | Movement, resources and inventory management |
| switches.cpp | Lift access, fuse installation and cabinet verification |
| simulator.cpp | Main gameplay and state transitions |
| logger.cpp | Save, load, summary and session audit |
| viewer_iface_core.cpp | Console interface and dashboard |
| util.cpp | Common utility functions |

## Directory Structure

- `include/` — Header files
- `src/core/` — C++ source files
- `data/` — Building map, initial state and test inputs
- `out/` — Saved game and summary reports
- `docs/` — Architecture diagram, flowchart and console screenshot

## Build Instructions

Requirements:

- g++ compiler
- C++17 standard

Run the following command from the project root directory:

```bash
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train.exe
```

## Run Instructions

For Windows PowerShell:

```powershell
.\last_train.exe
```

Select New Game or Load Game from the main menu. For a new game, enter a valid starting floor and room.

## Game Controls

| Option | Action |
|---|---|
| 1 | Move |
| 2 | Inspect Room |
| 3 | Collect Item |
| 4 | Use Item |
| 5 | Unlock Cabinet |
| 6 | View Building Map |
| 7 | View Objectives |
| 8 | Save and Exit |
| 9 | Quit Game |

## Initial Resources

| Resource | Initial Value |
|---|---|
| Energy | 100 |
| Time | 50 |
| Score | 0 |
| Inventory | Empty |
| Emergency Trips | 0 |

Invalid actions do not consume energy or time.

## File Handling

- `building.txt` stores the static building layout.
- `initial-state.txt` stores initial game settings.
- `savegame.txt` stores the player's saved game state.
- `game_summary.txt` records the final result, score, remaining resources, objectives and session audit.

The original building map is never overwritten.

## Save and Resume

Select option 8 during gameplay to save and exit.

Restart the application and select Load Game from the main menu to restore the saved player state.

## Determinism Testing

Identical initial states and input sequences produce reproducible gameplay results.

Run the following commands in Windows PowerShell:

```powershell
cmd /c ".\last_train.exe < data\test_victory.txt > out\run1.txt"

Copy-Item out/game_summary.txt out/summary1.txt

cmd /c ".\last_train.exe < data\test_victory.txt > out\run2.txt"

Copy-Item out/game_summary.txt out/summary2.txt
```

Compare both console outputs and summary reports:

```powershell
fc.exe .\out\run1.txt .\out\run2.txt

fc.exe .\out\summary1.txt .\out\summary2.txt
```

Expected comparison result:

```
FC: no differences encountered
```

## Test Results

| Parameter | Successful Mission Result |
|---|---|
| Mission Result | VICTORY |
| Final Score | 520/520 |
| Remaining Energy | 22 |
| Remaining Time | 2 |
| Passenger | Rescued |
| Cat | Secured |
| Lift 2 | Repaired |
| Train | Prepared and Boarded |

## Known Limitations

Session audit history is maintained during uninterrupted gameplay. Previous audit history may be overwritten when a new game is started before resuming an older saved game.

## Conclusion

The project demonstrates procedural C++ programming, modular design, resource management, navigation, file persistence and deterministic simulation.