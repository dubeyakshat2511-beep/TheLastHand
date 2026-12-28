# Wave Spawner

## 1. Purpose
(2–3 sentences in your own words explaining what the wave spawner does—from reading wave JSON files and checking their rules to spawning enemies on a timer during a wave.)

## 2. Key files
- `src/wave.hpp` and `src/wave.cpp` — (1 short line on what lives here)
- `src/wave_system.hpp` and `src/wave_system.cpp` — (1 short line on what lives here)
- `data/waves/` — (`default.json`, `armored.json`, `siege.json`)

## 3. Key types and functions
- `SpawnGroup` — (1 line: enemy id, count, interval, delay)
- `WaveDef` — (1 line: groups that run together in one wave)
- `WaveSet` — (1 line: full set of waves loaded from one JSON file)
- `SpawnerState` — (1 line: elapsed time and spawned count per group)
- `LoadWaveFile` — (1 line)
- `LoadAllWaveSets` — (1 line)
- `ValidateWaveSets` — (1 line)
- `StartWave` — (1 line)
- `UpdateSpawner` — (1 line)
- `WaveFinished` — (1 line)

## 4. How it fits
- What it uses: (mention `common.hpp`, `json_util.hpp`, `GameState`, `Enemy`, and `state.data.FindEnemy(...)` in your own words)
- What calls it: (mention that the game loop/loader calls `LoadAllWaveSets` / `ValidateWaveSets` at startup and `StartWave`, `UpdateSpawner`, `WaveFinished` during a wave—or say clearly if you didn't check the exact caller file)

## 5. Gotchas
1. (Explain the `while` loop vs `if` check in `UpdateSpawner`—why multiple enemies can spawn in a single frame if `dt` is large or `interval` is short.)
2. (Explain the unchecked `*state.data.FindEnemy(group.enemy)` dereference—it assumes validation already guaranteed the enemy ID exists.)
3. (Optional: mention the hard limits in `wave.hpp`/`wave.cpp`—max 30 waves, 10 groups per wave, count 1–200, interval 0.1–10s, delay 0–60s, or that `StartWave` does not clear `state.enemies`.)

## 6. Try it
Command run from the repo root:
```powershell
.\build\the_last_hand.exe --validate