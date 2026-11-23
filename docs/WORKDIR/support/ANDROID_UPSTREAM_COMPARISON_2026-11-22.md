# Android Upstream Comparison: tarek369, l3ad3r1, MYSOREZ Against This Fork

Date: 2026-11-22
Compared against: `ashrid/GeneralsZH-Android` `main` at `27e8a733f` plus the
uncommitted edits in the worktree (2026-10-01) and in the DXVK submodule
(2026-08-02, 2026-09-30)
Plan that acts on this report: `docs/WORKDIR/planning/PLAN-023_ANDROID_UPSTREAM_SELECTIVE_SYNC.md`

Status update, 2026-11-23: ten items, A1 to E1, and two new diagnostics (`[gxmiss]` for
a texture that cannot load, adapted from MYSOREZ `949d2dba` and `d09fc785`, and `[gxbig]`
for mounted or failed archives, from `7ff39097`) are implemented, committed on `main`,
build-verified for Android and corrected after two review rounds; none is device-verified.
See `android.md` section 11.1 and the Progress Log in PLAN-023. The "our tree" statements
below record the tree at `27e8a733f` before those edits and are kept as the point-in-time
audit.

## Purpose

Record what three sibling Android ports of Zero Hour contain relative to this
fork, item by item, so the useful parts can be taken without merging divergent
histories. Every "our tree" statement below was checked against the WSL
worktree on 2026-11-22. Line numbers refer to that worktree.

## 1. Scope and Method

Compared lineages:

- `tarek369/GeneralsZH-Android`: the GitHub parent of this fork.
- `l3ad3r1/GeneralsZH-Android`: a sibling fork of the same parent.
- `MYSOREZ/GeneralsZH-Android-Port`: an independent fork of the common root
  `ammaarreshi/Generals-Mac-iOS-iPad`. It states in its README that it is not
  built on tarek369's port.

Method:

- `git merge-base` against our `main` for each lineage, then the commit list
  and the per-commit diffs since that base.
- For each candidate fix: read the source diff, then grep or read our tree for
  the same code.
- Cherry-pick applicability for the parent's nine commits with
  `git merge-tree --write-tree` (no worktree change).

Not done: no build, no device run, no runtime reproduction of any item.
MYSOREZ was cloned without blob contents (`--filter=blob:none`) because its
history is about 20 GB (APKs are committed under `apk/`).

## 2. Lineage at a Glance

| | This fork | tarek369 (parent) | l3ad3r1 | MYSOREZ |
|---|---|---|---|---|
| Audited tip | `27e8a733f` (2026-08-02) | `52cbb68e4` (2026-09-08) | `536401d40` (2026-10-01) | `a520ed1b` (2026-11-01) |
| Fork parent on GitHub | tarek369 | ammaarreshi/Generals-Mac-iOS-iPad | tarek369 | ammaarreshi/Generals-Mac-iOS-iPad |
| Merge-base with our `main` | - | `467d129cc` (2026-07-14) | `467d129cc` | `c5c8c4d3e` (2026-07-05) |
| Commits ahead of that base | 109 ahead of `467d129cc`; 125 ahead of `c5c8c4d3e` | 9 | 104 | 1491 (1476 non-merge) |
| Files changed since that base | 175 since `c5c8c4d3e` | 17 | 111 | 2122 |
| Files changed on both sides | - | - | - | 57 |
| Stars / forks | 0 / 0 | 83 / 17 | 2 / 2 | 118 / 53 |
| Releases (latest eight listed) | none | v0.1 to v0.4-android | v0.9 to v1.1 | v1.1.5 to v1.4.2 |
| Maintenance | active, last push 2026-08-02, later work uncommitted | last push 2026-09-08 | ended (handover document) | active, pushed 2026-11-17 |
| Package / minSdk | `me.generalsx.zh` / 24 | same as ours | same as ours | `com.generalsx.zerohour` / 28 |
| Engine | Zero Hour | Zero Hour | Generals + Zero Hour | Generals + Zero Hour, 30 Hz and 60 Hz builds |
| Renderer | DXVK 2.x fork, bundled Turnip | DXVK 2.x fork | DXVK Native 1.9.2b, SwiftShader preview for Mali | DXVK 2.x (Vulkan 1.1 adaptive, Mali-G76 patches, optional Turnip) plus a native D3D8-to-GLES 3.0 backend that is the default |
| Memory pool | off (preset and Gradle; uncommitted) | on | not checked | off (`6ac5de81`) |
| Base vintage | fbraz3/GeneralsX lineage, July 2026 layout | same | same | TheSuperHackers mainline synced to about PR #2854; `ControlBar` and the message translators live under `Core/` |

Layout consequence: MYSOREZ patches for files that mainline moved (for
example `LookAtXlat.cpp`, `ControlBar.cpp`, `Mouse.h`) cannot be applied by
path to our tree. Patches for un-moved files (`W3D`, `Libraries`,
`OpenALAudioDevice`, `ArchiveFileSystem`, `INI`) keep their paths.

License: all three carry GPL v3 for the engine code, same as this fork.
Ported code should name its source repository and commit.

## 3. Where This Fork Stands

What the comparison did not find elsewhere:

- Host-run regression tests that compile real engine sources with
  `__ANDROID__` defined (`tests/`, for example `android_fallback_test`).
- The Android loose-mod lookup order implemented inside the engine (GameData
  loose files, then selected-mod loose files, then archives) using
  fixed-buffer `snprintf` plus `stat()`. l3ad3r1 documents loose mod files as
  a limitation; MYSOREZ packs loose mod files into archives for the engine
  instead (`04029a67`).
- The in-game Mods picker reachable from the main menu.

Work that exists only in this worktree (nothing on GitHub):

- Seven modified files dated 2026-10-01: the OpenAL in-use
  buffer fix, the `RTS_GAMEMEMORY_ENABLE=OFF` preset and Gradle arguments,
  `GameMemoryNull.cpp` as a passive allocator, and the matching notes in
  `android.md` and `context.md`.
- Two uncommitted files inside `references/fbraz3-dxvk`: the
  `GX_VULKAN_LIBRARY` bridge in `src/vulkan/vulkan_loader.cpp` (2026-08-02,
  needed by the committed Turnip feature) and a memory-order change in
  `src/dxvk/dxvk_memory.h` (2026-09-30).

Housekeeping: local `main` tracks `upstream/main` (tarek369), not
`origin/main`; `android/app/build.gradle` still says versionCode 1 and
"0.1-android" (lines 26-27).

## 4. Capability Matrix

"not checked" means the other repository was not inspected for that row.

| Capability | This fork | tarek369 | l3ad3r1 | MYSOREZ |
|---|---|---|---|---|
| Game data (`.big`) import without adb | not supported in-app (`android.md` lines 726-729 and 798-801) | v0.4 launcher; users report "Import failed: Invalid URI" (issues #14, #15) | launcher importer into internal storage | launcher Setup with an in-app folder browser using "All files access"; lists missing archives |
| `SkirmishScripts.scb` import | in-app, gates SDL start | not checked | importer accepts `.scb` | launcher warns when the file is missing |
| Mod archives | `.big` only (`ArchiveFileSystem.cpp:345`) | `.big` only | `.big` and `.gib` | managed mods; `.gib` renamed to `.big` |
| Loose mod files | engine lookup order above | no | documented limitation | packed for the engine at start |
| Touch input | synthetic mouse gestures (`SAGE_MOBILE`) | same base | gesture layer that also emits synthetic mouse events | native touch, no pointer emulation |
| Physical mouse and keyboard | not covered by our hints (see D1) | same base | fixed on device | mouse, touchpad mode, keyboard codes |
| Audio | OpenAL; README lists audio as in progress | OpenAL forced to oboe through `alsoft.conf` (v0.4) | OpenAL | OpenAL, reported working |
| Video | off (`RTS_BUILD_OPTION_FFMPEG=OFF`) | off | FFmpeg with tap-to-skip | FFmpeg with tap-to-skip |
| Online | legacy GameSpy UI | not checked | not checked | GeneralsOnline client and LAN |
| Launcher, log viewer, updates | none | launcher stub (v0.4) | launcher and log export | launcher, log viewer, signed updates |
| CI for Android | none | none | `.github/workflows/build-android.yml` | `build-android.yml` and release workflows |
| Crash symbolizer | none | not checked | not checked | `scripts/qa/symbolize-android-crash.py` |

## 5. Candidate Items

Verdicts: `Take` (apply, possibly adapted), `Check` (confirm reachability or
read the hunk first), `Gate` (needs a decision), `Evaluate` (larger or needs a
device), `Skip`.

Risk is the risk of applying the change to our tree, not the value.

### A. Engine crash and correctness fixes

| ID | Item | Source | Our tree today | Verdict | Risk |
|---|---|---|---|---|---|
| A1 | Tree-buffer bounds and null guards in `unitMoved`, `pushAsideTree`, `updateTreePosition` | tarek369 `ed857fae6` | missing: only a `treeType<0` guard at `W3DTreeBuffer.cpp:1183`; upstream closed the reporter's crash | Take (cherry-pick the `.cpp`) | Low |
| A2 | `INIException` double-free | MYSOREZ `082983fe` | present: `GameEngine.cpp:866` and `:1098` catch by value; `INIException.h:30-48` owns a raw pointer and has no copy constructor | Take (adapt) | Low |
| A3 | INI failure reporting: keep the precise exception, log the `ErrorCode` | MYSOREZ `082983fe`, `e27f2b22` | partly covered: `INI.cpp:463-488` logs `std::exception` type and text on Android; a raw `ErrorCode` throw reaches `catch (...)` at line 472 with no code; the reported line is the block start | Take (adapt); closes `AGENTS.md` gotcha 6 | Low |
| A4 | Unknown `CommandButton` command token | MYSOREZ `fb5dbd2f` | present: `ControlBar.cpp:557` throws `INI_INVALID_DATA` | Gate: lenient parse or fail-fast | Low |
| A5 | Clamp FreeType glyph raster writes to the glyph cell | MYSOREZ `6a51aca3` | missing: `render2dsentence.cpp:1963-1984` writes `curr_buffer_p[dst_index + x_offset + col]` unclamped | Take (adapt, code only) | Low |
| A6 | Sorting renderer: chunk draws at the 16-bit index limit | TheSuperHackers PR #2783, carried by MYSOREZ `5d4f669e` | missing: `sortingrenderer.cpp:511-517` is still the commented-out `@todo` | Take from mainline | Low |
| A7 | Match archive extensions case-insensitively | MYSOREZ `7ff39097` | missing on the cwd-relative branch: `StdLocalFileSystem.cpp:513`; the Android loose listing at line 161 already uses `strcasecmp` | Take (adapt) | Low |
| A8 | Show a dialog on fatal init errors on Android | MYSOREZ `ff023f54` | missing: `Debug.cpp:858` is a comment saying a dialog would need `SDL_ShowSimpleMessageBox` | Take (adapt) | Low |
| A9 | Print the `ReleaseCrash` reason to stderr | MYSOREZ `9f718ea5` | not checked | Check | Low |
| A10 | Null-guard batch | MYSOREZ `e1a80ecd`, `b0612f00` (mainline PR #2893), `bc3367f2`, `680b0e8f` | `UserPreferences.cpp:245, 430, 779, 826` dereference `TheGameSpyInfo` unguarded; `dx8wrapper.cpp:1114` registers an adapter only when it has display modes, so `Get_Render_Device_Desc` can index an empty table | Take selectively after a reachability check | Low |

Notes:

- A1 is client-side render code; no simulation state is touched. The upstream
  commit also adds `docs/DEV_BLOG/2026-08-DIARY.md`; take only the source file.
- A2 fires exactly when an INI error is being reported: the copy and the
  original both `delete[]` the message. The visible result is a Scudo abort
  that hides the real parse error.
- A7 matters for installs whose archives are named `TerrainZH.BIG`; on
  Android those archives are skipped at discovery.
- A8 and A9 matter for the `AGENTS.md` rule that a launch must not fail
  silently.
- Our fork already has the Android guard in `buildFilteredResolutions`
  (`W3DDisplay.cpp:598-614`) and skips the music-presence quit on Android
  (`GameEngine.cpp:612-619`), so those two MYSOREZ fixes are covered.

### B. Audio (OpenAL)

| ID | Item | Source | Our tree today | Verdict | Risk |
|---|---|---|---|---|---|
| B1 | Pause means pause, not stop; pause on background and resume on foreground | MYSOREZ `208d722a` | missing: `OpenALAudioManager.cpp:621` `pauseAudio` calls `alSourceStop` on playing samples | Take (adapt) | Medium |
| B2 | Least-recently-used sample cache eviction | MYSOREZ `b1a0f8ee` | missing: eviction is map order (`android.md` 10.8) | Take (adapt, without the `GX-PERF` logging) | Medium |
| B3 | Decode `.wav` samples natively; stop quadratic FFmpeg buffer growth | MYSOREZ `fd11a039` | not checked | Take (adapt) after reading the hunk | Medium |
| B4 | Remember names that are not loose files | MYSOREZ `eac2984a`, `d60fd791` | missing: every asset open tries the local file system first | Take (adapt), after A7 | Medium |
| B5 | Release a stream only at real end of data | MYSOREZ `98e3cca6` | `OpenALAudioStream.cpp` has an `m_endOfData` latch; the manager call site was not read | Check | Low |

Already in our tree: a newly cached sample starts with one user (MYSOREZ
`2c057dba`; ours is the uncommitted `m_openCount = 1` fix) and detaching a
finished buffer before returning it to the cache (`5223de31`).

Not applicable: `2b2ea731` (a stray `source = 0`). MYSOREZ's line came from
its own trace flag; the `source = 0` branches at
`OpenALAudioManager.cpp:928` and `:987` in our tree are the legitimate
"nothing to replace" path.

### C. Mods

| ID | Item | Source | Our tree today | Verdict | Risk |
|---|---|---|---|---|---|
| C1 | Load `*.gib` archives from the mod directory | l3ad3r1 `cbed49109` | missing: `ArchiveFileSystem.cpp:345` loads `*.big` only; no `.gib` handling in the importer | Take (adapt to our `retailScan` parameter); respect `AGENTS.md` gotcha 2 | Low to Medium |
| C2 | Decode DXT2, DXT3 and DXT4 | l3ad3r1 `c9f9e2b1c` (`ddsfile.cpp` hunk only) | missing: `ddsfile.cpp:954-960` returns white, `:1132-1138` returns false | Take | Low |
| C3 | Mod archives in subfolders | MYSOREZ `ed7d5cb8` | `StdLocalFileSystem.cpp:542-545` recurses with the bare subdirectory name; whether our loader asks for subdirectories was not checked | Check | Low |

Notes:

- C1: GenLauncher-distributed mods such as Rise of the Reds ship `.gib`
  (a BIGF container with another extension). Without it `-mod` silently loads
  nothing from such a folder. The `dx8renderer.cpp` part of `c9f9e2b1c` is a
  texel-readback probe and must not be taken.
- C2 only shows on GPUs that cannot sample DXT natively, where the engine
  decompresses on the CPU. Our tested devices (Adreno 830) sample DXT
  natively; the README also lists Mali-G77-class GPUs, which do not.

### D. Input

| ID | Item | Source | Our tree today | Verdict | Risk |
|---|---|---|---|---|---|
| D1 | `SDL_HINT_MOUSE_TOUCH_EVENTS=0` and `SDL_HINT_ANDROID_TRAP_BACK_BUTTON=1` | l3ad3r1 `64c393b75` | missing: `SDL3Main.cpp:975` sets only `SDL_HINT_TOUCH_MOUSE_EVENTS`; `handleTouchEvent` does not filter `SDL_MOUSE_TOUCHID` | Take | Low |
| D2 | Edge-scroll only with a real mouse | l3ad3r1 `3a636c781`, corrected by `64c393b75` | missing: `LookAtXlat.cpp:356` is ungated and there is no `isPhysicalMousePresent` | Take (adapt) | Low |
| D3 | Cancel the right-button scroll when a higher-priority translator destroys the click | MYSOREZ `1e3780d7` | same pattern present (`SCROLL_RMB` plus `DESTROY_MESSAGE`, no cancel) | Take (adapt) | Low |
| D4 | Wait for a non-degenerate `ANativeWindow` (Quest 3) | tarek369 `67c20922e` | missing: `SDL3Main.cpp:1053-1071` waits for the pointer only | Evaluate: measure first | Medium |

Notes:

- D1: without the first hint a real mouse also raises finger events, so a
  mouse drag becomes a touch drag and clicks arrive twice; without the second
  the right button arrives as BACK. l3ad3r1 verified the double delivery on a
  device; we have not reproduced it.
- D2: do not gate on `SDL_HasMouse`; l3ad3r1 measured it as false on Android
  with a mouse attached (`64c393b75`). Latch on a real mouse event instead.
- D3: invisible with a mouse, visible on touch, where no pointer stream keeps
  the scroll vector near zero.
- D4: upstream creates its Android window visible; our fork creates it hidden
  and shows it later (`636382b9d`). If the hidden window reports a 1x1 buffer,
  the guard waits out its 5 second timeout on every launch.

### E. Textures and text

| ID | Item | Source | Our tree today | Verdict | Risk |
|---|---|---|---|---|---|
| E1 | Lift the hardcoded 1:8 texture aspect limit | TheSuperHackers PR #2788, carried by MYSOREZ `cfbfe0dc` | missing: `textureloader.cpp:418` compares against 8 | Take from mainline | Low |
| E2 | Texture reduction fixes | TheSuperHackers PRs #2789 and #2814 | not checked | Evaluate | Medium |
| E3 | Lay out glyphs by their advance, not the widened cell | l3ad3r1 `b2d4dfda` | same code shape as the pre-fix (`render2dsentence.cpp:1930-1936`, `:1992`); the spacing symptom was not inspected on our build | Evaluate (visual) | Low |

### F. Build, QA and user flow

| ID | Item | Source | Our tree today | Verdict | Risk |
|---|---|---|---|---|---|
| F1 | Version identity: `versionCode` from major, minor, patch | MYSOREZ `android/app/build.gradle` (`10402` / `1.4.2`); tarek369 `068454b05` | `versionCode 1`, `"0.1-android"` (`build.gradle:26-27`) | Take (our own numbers) | Low |
| F2 | Manual Android CI workflow producing a revision-named APK | MYSOREZ and l3ad3r1 `.github/workflows/build-android.yml` | none: `.github/workflows` has no Android or APK job | Take (adapt) | Low |
| F3 | Tombstone symbolizer | MYSOREZ `scripts/qa/symbolize-android-crash.py` | none under `scripts/` | Take (port) | Low |
| F4 | Game-data import through the Storage Access Framework, with a list of missing archives | references: MYSOREZ `DataPackInstaller.java`, `SetupActivity.java`; l3ad3r1 `GameDataImporter.java`; tarek369 `MainActivity.java` | documented gap (`android.md` lines 726-729 and 798-801) | Build ours on the existing mod tree walk | Medium |
| F5 | Export or share the engine log from the app | references: MYSOREZ `LogViewerActivity.java`; l3ad3r1 `176e0bf1b` | none | Build ours | Low |
| F6 | PCH-less and engine-scoped ASAN builds | tarek369 `6a426cd80`, `6485a1114` | missing: `cmake/compilers.cmake:74-81` adds `-fsanitize=address` globally | Take when a heap-corruption hunt needs it | Low |

Notes:

- F4 constraints from `AGENTS.md`: the importer must stay on SAF, stay
  API-24 compatible, and release the SDL startup gate on every exit path.
  MYSOREZ's picker is the opposite design ("All files access" plus a plain
  `java.io.File` browser, minSdk 28); use it for the user flow and the
  missing-archive list only.
- F4 pitfall, confirmed by tarek369 issue #15: their launcher reads the
  picked tree with `DocumentsContract.getDocumentId`, and users get
  "Import failed: Invalid URI: content://.../tree/primary%3ADownload%2FGameData".
  Our `GameActivity.walkAndCopy` already uses `getTreeDocumentId`. The cause
  is inferred from the error text, not reproduced.
- F6: upstream reports the NDK r27 ASAN runtime itself crashes with SIGILL on
  its OnePlus Pad, and our README names NDK r27.

### G. DXVK submodule (`references/fbraz3-dxvk`)

| ID | Item | Source | Our tree today | Verdict | Risk |
|---|---|---|---|---|---|
| G1 | Reference-count memory order: relaxed increment, release decrement plus an acquire fence before delete; same audit for `DxvkGpuEvent`, `DxvkGpuQuery`, `DxvkEvent` | MYSOREZ `Patches/dxvk-resource-refcount-memory-order.patch` and two companion patches | uncommitted change in `src/dxvk/dxvk_memory.h` switches the decrement to `memory_order_release` only; no acquire fence, no audit of the other classes | Align (adapt) | Medium |
| G2 | Vulkan 1.1 adaptive path and about 20 Mali-G76 fallback patches | MYSOREZ `Patches/dxvk-*.patch` | none | Evaluate; needs a Mali device | High |

Note on G1: ARM's weaker memory model is the reason both forks changed this
code; a release without the matching acquire still lets a thread observe a
recycled allocation.

### H. Mainline Delta Carried by MYSOREZ

MYSOREZ's history carries 42 commits that cite TheSuperHackers pull requests
#2056 to #2854. Our history cites none of those numbers, and two spot checks
(A6, E1) show the fixes absent. The complete list of PR numbers seen is in
section 9. Treat MYSOREZ as an index of what mainline fixed after our base,
and take those fixes from the mainline repositories, not from MYSOREZ.

## 6. Skipped on Purpose

- tarek369 `bc473e313` (memory pool stays on): contradicts the pool-off
  contract in `AGENTS.md`.
- tarek369 `068454b05`, lint part: disabling release lint contradicts the
  `AGENTS.md` rule that lint is a regression gate.
- tarek369 `068454b05`, `alsoft.conf`: our log already records OpenAL
  selecting Oboe on device (`android.md`, 2026-10-01 entry).
- tarek369 diaries `02558e3e2` and `52cbb68e4`, and the diary inside
  `ed857fae6`: they describe another repository's releases and issue numbers.
  The two facts worth keeping are recorded in section 10.
- tarek369 `6b45ffa8a` and the `SDL_free` half of `67c20922e`: already fixed
  here on 2026-07-10 (`96cb37a13`, `d2cef9631`).
- l3ad3r1 `8eead8fd3` (terrain shader null guards): its trigger is shader
  creation failing on DXVK Native 1.9.2b. Our DXVK 2.x path creates those
  shaders, which is why the game renders at all.
- l3ad3r1 `cee468c5c` (`-noshadowvolumes` in release builds): a performance
  option; the same commit adds a mesh probe to `dx8renderer.cpp`.
- l3ad3r1 `c9f9e2b1c`, `dx8renderer.cpp` part: a texel-readback probe.
- l3ad3r1 FFmpeg video, dual-engine APK, DXVK Native 1.9.2b, SwiftShader
  preview, mod downloader: product decisions, not fixes.
- MYSOREZ GLES renderer, native touch, GeneralsOnline, language packs, 60 Hz
  simulation, launcher updates: product features on a different base.
- MYSOREZ simulation alignments that match the GeneralsOnline PC client
  (trig in double, NaN to int, `RETAIL_COMPATIBLE_PATHFINDING` off, RNG
  stream split): they optimise for cross-play with a rebuilt PC client.
  `AGENTS.md` requires retail compatibility and determinism, so each one
  would need its own decision.

## 7. Reference Reading in the Other Repositories

- MYSOREZ `docs/port/ANDROID_PORT.md`: architecture, device and driver matrix,
  first-run flow, diagnostic marker files.
- MYSOREZ `docs/port/PORT_STORY.md`: includes the allocator hunt.
- MYSOREZ `docs/WORKDIR/AUDIO-DROPOUT-AUDIT.md` and
  `AUDIO-STREAM-STARVATION.md`: the evidence behind B1 and B5.
- MYSOREZ `docs/port/RELEASE_CHECKLIST.md`.
- l3ad3r1 `docs/WORKDIR/reports/FINAL_MAINTENANCE_HANDOVER.md`.

## 8. Not Verified

- At audit time nothing in section 5 was built or run. Since then eleven items were
  applied, build-verified for Android and reviewed adversarially; the Progress Log in
  PLAN-023 lists what is still untested. Every item still needs a device run.
- The Scudo abort described in A2 is inferred from the code, not reproduced.
- The "Invalid URI" cause in F4 is inferred from the issue text.
- C3 was read later: the loader asks for subdirectories, but the listing is re-based one
  level below the scan root (`android.md` 11.2). E2's hunks were read and do not apply.
  Not read: whether our stream release path is correct (B5), and the B3 and A9 hunks.
- Upstream (tarek369) still reports an intermittent DXVK free-list
  corruption (`52cbb68e4`) and a launch crash on Mali-G610 with v0.4
  (issue #15). Our fork has only been tested on Adreno 830 tablets.

## 9. Re-running This Comparison

Pinned revisions:

| Repository | Revision |
|---|---|
| tarek369/GeneralsZH-Android | `52cbb68e4` |
| l3ad3r1/GeneralsZH-Android | `536401d40` |
| MYSOREZ/GeneralsZH-Android-Port | `a520ed1b` |

In a scratch directory, with this worktree added as a read-only remote:

```bash
git clone https://github.com/l3ad3r1/GeneralsZH-Android l3ad3r1
git clone --filter=blob:none --no-checkout \
    https://github.com/MYSOREZ/GeneralsZH-Android-Port mysorez
cd mysorez
git config diff.renames false   # rename detection would fetch committed APK blobs
git remote add ours /home/rashid/.projects/GeneralsZH-Android
git fetch ours main:refs/remotes/ours/main
git merge-base ours/main origin/main
git log --no-merges --format='%h|%ad|%s' --date=short \
    $(git merge-base ours/main origin/main)..origin/main
```

Do not run `git diff --stat` or `git log --stat` in the MYSOREZ clone: both
need blob contents and fetch them one by one.

Mainline pull requests cited by MYSOREZ commits since our common base:
#2056 #2197 #2296 #2597 #2701 #2736 #2759 #2760 #2761 #2765 #2773 #2783
#2784 #2788 #2789 #2790 #2791 #2792 #2794 #2796 #2798 #2803 #2805 #2808
#2809 #2810 #2811 #2814 #2816 #2817 #2818 #2819 #2826 #2829 #2830 #2835
#2836 #2838 #2840 #2848 #2849 #2854, and #2893 named in a commit body.

## 10. Facts Worth Keeping From the Parent's Diaries

- Upstream reproduced the SDL storage-path double free on an API-36 emulator
  and symbolised it to the same call this fork fixed on 2026-07-10
  (`d2cef9631`). That is independent confirmation of the root cause in
  `android.md` 10.10.
- Upstream v0.4 still has an open intermittent `DxvkResourceAllocationPool`
  free-list corruption and a launch crash on Mali-G610 (issue #15). Neither
  has been looked for on our build.
