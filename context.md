# Current Progress & Context

*Last updated: 2026-07-11*

A quick-status companion to [`README.md`](README.md). For the full story, read
[`android.md`](android.md) (canonical engineering log) first.

## TL;DR

The Android port boots, renders the main menu, accepts touch input, loads mods, and
**skirmish is playable**. Current focus: a **skirmish gameplay bug** — the enemy AI
spawns as a neutral faction. Root cause is diagnosed; the fix is pending a runtime
diagnostic log from a booting build.

## What works

- Engine init (all subsystem stores), DXVK D3D8→Vulkan rendering, main menu with text.
- Touch input (tap / drag / pinch), on-device stability (3 boot crashes fixed 2026-07-10).
- Mod loading (`mod.txt` / Intent extra) — verified on-device.
- **Skirmish boots and is playable** end-to-end.

## Current focus — skirmish enemy-AI bug

**Symptom:** in skirmish, the enemy team spawns as a **neutral faction** — no AI
controller, no victory condition, structures are capturable, units won't auto-attack.
The player's chosen color (e.g. red) isn't applied to the enemy.

**Root cause (diagnosed, fix pending):** the AI `Player` object is never created from its
GameInfo slot during `GameLogic::startNewGame`, so the map's player-2 start objects fall
back to **neutral ownership**. The whole skirmish-start path is correct by inspection, so
the defect is in *runtime data* (the AI slot's state at game-start), not logic.

**Why not fixed yet:** confirming the exact runtime condition needs a `[SKIRMISH]` log
from a **booting** instrumented build. The instrumented source is ready (16 probes in
`Player.cpp`, `PlayerList.cpp`, `GameLogic.cpp`), but the maintainer's build environment
hits an **Adreno driver boot crash** (SIGSEGV in `vkCreateAndroidSurfaceKHR` — a driver
defect, exhaustively ruled out as engine/DXVK-fixable; 9+ attempts + Oracle consult).
A build from a working environment boots fine.

**Next step:** rebuild the instrumented engine in a working env → start a skirmish →
capture `adb logcat -d -s GeneralsX:V > skirmish-diag.log` → apply the pre-built decision
tree (`slot[N]: state=? isOccupied=?` is the key line) → fix → remove probes.
Runbook: [`docs/WORKDIR/support/SKIRMISH_LOG_CAPTURE.md`](docs/WORKDIR/support/SKIRMISH_LOG_CAPTURE.md).

## Known limitations

- **Audio playback:** OpenAL backend fixed (opensl selected), but the **decoder is
  blocked** — FFmpeg can't build for arm64-android (upstream vcpkg#33963). Real audio
  needs a working FFmpeg build or an alternate decoder.
- **Video:** FFmpeg stubbed (same upstream blocker).
- **Boot crash in some build environments:** Adreno driver defect in
  `vkCreateAndroidSurfaceKHR` (see README §Skirmish Bug Investigation). Affects
  instrumented/rebuilt apks from the affected env; the release build boots.

## Key docs

- [`README.md`](README.md) — full status, how-to-play, build, chain-of-thought.
- [`android.md`](android.md) — canonical engineering log of every Android bug found + fixed (**read first**).
- [`docs/WORKDIR/support/SKIRMISH_LOG_CAPTURE.md`](docs/WORKDIR/support/SKIRMISH_LOG_CAPTURE.md) — runbook to capture the skirmish diagnostic log (immediate next step).
- [`AGENTS.md`](AGENTS.md) — instructions for AI coding agents on this repo.

## Recent session (2026-07-11)

1. Confirmed skirmish boots + is playable.
2. Discovered + diagnosed the enemy-AI-spawns-neutral bug (root cause: AI Player not
   created from its slot → neutral ownership).
3. Built `[SKIRMISH]` instrumentation (16 probes) to pinpoint the exact runtime condition.
4. Hit + exhaustively characterized a boot crash in the maintainer's build env (Adreno
   driver defect, not engine-fixable).
5. Wrote the capture runbook + this progress doc. Awaiting a `[SKIRMISH]` log from a
   working build environment to finish the fix.

## Session 2026-09-30 — Android Memory Hardening & Translation Plan

### Phase 1 Complete: Configuration & Allocator Baseline ✅
- Forced `RTS_GAMEMEMORY_ENABLE=OFF` in `CMakePresets.json` for `android-vulkan` preset (aligns with AGENTS.md build contract).
- Removed inactive 384MB DMA threshold code from `Core/GameEngineDevice/Source/GameMemoryNull.cpp` (dead code reduction).
- Rebuilt and verified on-device launch stability.

### Blocked: `/hyperplan` Adversarial Planning
- `/hyperplan` requires `team_create`, `team_task_create`, `team_send_message` tools.
- These tools were **NOT exposed** in this session despite `team_mode.enabled: true` in `~/.config/opencode/oh-my-opencode.jsonc`.
- Root cause: runtime/tool-loading issue, not a Hephaestus limitation.
- **Action required**: Restart OpenCode so team mode tools load properly, then re-invoke `/hyperplan`.

### Next Steps (After Restart)
1. Restart OpenCode to load `team_*` tools.
2. Re-invoke `/hyperplan` with request: "create proper plan and then apply it. find actual ways to improve memory allocation and how the game is translated to android".
3. After hyperplan completes, proceed with:
   - **Phase 2**: DXVK memory allocator audit for Adreno/Turnip (limit virtual address reservations, prevent 19GB VmSize exhaustion).
   - **Phase 3**: LRU eviction at cache boundaries (OpenAL audio, W3D textures) with null-safe proxy allocators.
   - **Phase 4**: Replace `ru_maxrss` telemetry with sampled `/proc/self/status` VmRSS/VmSize logging during gameplay.

### Relevant Files (This Session)
- `CMakePresets.json` — `RTS_GAMEMEMORY_ENABLE=OFF` forced for android-vulkan preset.
- `Core/GameEngineDevice/Source/GameMemoryNull.cpp` — dead DMA threshold code removed.
- `~/.config/opencode/oh-my-opencode.jsonc` — `team_mode.enabled: true` (set but tools not loaded this session).

### Active Modes
- Ponytail: full
- Caveman: full

## Session 2026-10-01 — Allocator/Audio Device QA + OpenAL Eviction Hyperplan

### Done (uncommitted)
- `GameMemoryNull.cpp` now passive: no budget accounting, no allocation-triggered archive eviction; malloc/free, zero-init, global operators, RSS/fd telemetry kept.
- `RTS_GAMEMEMORY_ENABLE=OFF` forced in both `CMakePresets.json` and `android/app/build.gradle`.
- `OpenALAudioCache.cpp`: rejects decoded PCM >14 MiB before `alBufferData`; no truncated PCM; accounting uses decoded bytes.
- Android build + package passed; APK v2/v3 signed. Installed APK SHA-256 `c9782503520cb272ac08a80b6cd8147ba9ada09eb0650c4e05af91ae898550f2` (host = device).

### Device results (Lenovo TB322FC, Android 16, serial HA2ADJWX)
- PASS: main menu renders with XenoForce; alive 3+ min; no fatal signal/Scudo/OOM; RSS ~615 MiB stable; no stale `DMA budget=` logs; OpenAL picked Oboe.
- FAIL: 59 × `AL_INVALID_OPERATION` "Deleting in-use buffer" in ~23.6s.
- Not tested: 14 MiB rejection path, human audibility.

### Root cause (5-seat hyperplan consensus)
- `closeBuffer` only decrements refcount; never detaches source.
- `notifyOfAudioCompletion` (2D/3D, `OpenALAudioManager.cpp:1682-1701`) and `startNextLoop` (`:2911`) release cache ref while stopped source still holds old `AL_BUFFER` → eviction deletes attached buffer → AL error + untracked memory.
- Worse: stale `m_bufferHandle` lets cache-reentrant `closeAnySamplesUsingFile` delete the transitioning `PlayingAudio` (UAF + invalidated `processPlayingList` iterator). Detach alone insufficient.

### Planned fix (Option A, manager-only; NOT implemented)
At all 3 sites: snapshot old → `m_bufferHandle = 0` → `if (src) alSourcei(src, AL_BUFFER, 0)` → `closeBuffer(old)` → `playSample*`.
Phases: RED host doctest `tests/openal_transition_test.cpp` (fallback: source-contract check) → GREEN edit `OpenALAudioManager.cpp` only → static `sg`/`rg` proof → android build/package → instrumented device probe → probe-free soak (≥23.6s, zero warnings) → `android.md` entry.
Deferred: cache delete/accounting atomicity in `releaseOpenAudioFile`/`freeEnoughSpaceForSample`. Out of scope: cache edits, 14 MiB policy, fading/stopped lists.

### Update (same day) — fix implemented, uncommitted
- Real root cause: `OpenALAudioCache.cpp` new entries had `m_openCount = 0` (Miles sets 1) → first player's buffer evictable while attached. Fixed (`m_openCount = 1` before insert).
- Option A also applied at all 3 transition sites in `OpenALAudioManager.cpp`. Alone it was insufficient (78 warnings / 120 s).
- Device: APK `ad7ef316…06f0ba` (host = device), 180 s XenoForce menu: 0 in-use deletes, 0 AL errors, 0 fatal. Logged in `android.md` §10.10.
- Remaining: in-match audio soak, audibility, 14 MiB path, deferred cache atomicity. Phases 2–4 (DXVK VA audit, LRU, VmRSS telemetry) untouched.

### Notes
- Use adb `/mnt/c/Users/force/AppData/Local/Android/Sdk/platform-tools/adb.exe` (37.0.0), not `/mnt/c/adb/adb.exe`.
- Wake/unlock device before soak (`input keyevent KEYCODE_WAKEUP; wm dismiss-keyguard`); a locked screen fakes a clean run (RSS ~179 MiB, no menu).
- Team-mode tools worked this session (previous blocker resolved); team run deleted.
- Nothing committed.
