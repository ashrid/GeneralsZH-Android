# PLAN-023 Android Upstream Selective Sync

Date: 2026-11-22
Owner: GeneralsX
Status: Partly executed; the applied items are committed on `main` (see Progress Log), build-verified and not device-verified

## Progress Log

2026-11-22 and 2026-11-23. "Applied" means the change is in the tree and the Android build
compiles it; no item has been run on a device. Per-item evidence and the device checklist
are in `android.md` section 11.1. Two review rounds have been run over this work: five
reviewers on 2026-11-22, then a red team and a blue team on four models on 2026-11-23. Their
confirmed findings are corrected.

| Item | State | Note |
|---|---|---|
| A1 | Applied | Code unchanged from `tarek369@ed857fae6`; comments re-tagged |
| A2 | Applied, host-tested | Deep copy plus catch by const reference, in both engines; `ini_exception_test` |
| A3 | Applied, validation pending | `INIErrorCode` named; a nested parser's message passes through; stable block and field names; logged on logcat. No host test of the real `INI::load` path yet |
| A4 | Applied, Android-only (owner decision) | `GUI_COMMAND_NONE`, inert in `ControlBar::processCommandUI`; the `[gxini]` line is capped at 40 names |
| A5 | Applied | Clamp only; unreachable lower-bound checks dropped |
| A6 | Applied | TheSuperHackers PR #2783; the vertex half of the limit is still open |
| A7 | Applied, host-tested | Every mask of every build that uses the file; the exact spelling is kept over a case variant; `path::string()` |
| C1 | Applied, validation pending | `.gib` after `.big`, in GenLauncher priority order; one `[gxbig]` line per sweep; a directory that mounts nothing is named. `archive_wiring_test` updated; built and run once by a reviewer |
| C2 | Applied, validation pending | Code line for line with `l3ad3r1@c9f9e2b1c`; checked against independent decoders in review; no host test of the real decoder yet |
| E1 | Applied | TheSuperHackers PR #2788 |
| New | Applied | DDS file name guard: only a real extension is rewritten |
| New | Applied | `[gxmiss]`: one site, no file probe, counted once the placeholder exists |
| C3 | Not done | The listing is re-based one level below the scan root; a fix needs a depth filter and a device measurement (`android.md` 11.2) |
| E2 | Not done | PRs #2789 and #2814 do not apply (4 of 13 and 9 of 14 hunks fail); manual merge plus a visual check |
| E3 | Not done | Changes every text label; visual check first |
| A8, A9, A10, D1 to D4, B1 to B5, F1 to F6, G1, G2 | Open | See the waves |

Verification on 2026-11-23: the Android build of `z_generals` exits 0; the `INI.h` change
forced a rebuild of the precompiled header and every user of it, 696 translation units, all
libraries and `libmain.so` relinked. `archive_filter_test` (10 cases, 38 assertions) and
`ini_exception_test` (4 cases, 14 assertions, under address and undefined-behavior
sanitizers) pass on the host. The named enum is caught across translation units by host
g++ and clang, where the unnamed one was not under g++. `path::string()` compiles with
x86_64 and i686 MinGW. Not run: the engine-linked host tests in their real environment (no
`generalsx/linux-builder` image; on this host GCC 13 hits an internal compiler error in a
CompatLib header and clang 18 rejects `WWLib/stringex.h`), the Generals base engine (not
built on this machine), and any device run (no device attached).

Decisions taken by the owner: A4 stays Android-only (2026-11-22); permanent load-time or
failure-path logging with a stable tag is allowed (AGENTS.md gotcha 7, 2026-11-22); the
author tag for agent-written annotations is `OmO`.

Wave 0 is still open in part: the owner's October work is uncommitted (it needs its own
commits, and its DXVK submodule part needs a branch that can be pushed), and `main` still
tracks `upstream/main`.

## Goal

Bring into this fork the fixes and capabilities it lacks from three sibling
Android ports (tarek369, l3ad3r1, MYSOREZ) and from the TheSuperHackers
mainline, as small independent commits on our own lineage.

Constraints that do not move:

- No merge of a sibling history. Our `main` is 109 commits ahead of the parent
  and 125 ahead of the base shared with MYSOREZ; MYSOREZ is 1491 commits ahead
  of that base on a newer layout.
- The contracts in `AGENTS.md`: memory pool off, SAF-only import that stays
  API-24 compatible, retail compatibility and gameplay determinism, lint as a
  regression gate, no game assets distributed.
- One fix per commit, Conventional Commits, a `GeneralsX @keyword` annotation
  that names the source repository and commit.

Evidence base: `docs/WORKDIR/support/ANDROID_UPSTREAM_COMPARISON_2026-11-22.md`.
Item IDs below (A1, F4, ...) are that report's.

## Why This Plan Exists

The parent repository is 9 commits ahead of this fork. Two of those commits
repeat fixes this fork made first; one is a crash fix this fork lacks. Two
sibling forks turned out to matter more than the parent: l3ad3r1 found engine
holes that exist here too (DXT3 decode, `.gib` mods), and MYSOREZ has been
tested by real users on many devices and fixed bugs that are still present in
our tree (an `INIException` double-free, pause implemented as stop, unclamped
glyph writes). Taking these one by one is cheap. Merging is not.

## Current Inventory Snapshot

33 candidate items from the comparison report, as audited; the current state of each is
in the Progress Log:

| Bucket | Count | Items |
|---|---|---|
| Take or adapt | 22 | A1, A2, A3, A5, A6, A7, A8, A10, B1, B2, B3, B4, C1, C2, D1, D2, D3, E1, F1, F2, F3, F6 |
| Build here, with the siblings as reference | 2 | F4, F5 |
| Align our uncommitted change with the fuller fix | 1 | G1 |
| Decision gate | 1 | A4 |
| Check first | 3 | A9, B5, C3 |
| Evaluate (larger, or needs a device we do not have) | 4 | D4, E2, E3, G2 |

Already covered in our tree, confirmed during the audit: the packager `-e`
check, the SDL path `SDL_free` double free, the Android guard in
`buildFilteredResolutions`, the music-presence quit, the OpenAL FFmpeg stub
guard, the new-sample reference count, and the detach-before-recache change.

## Scope Rules

Include:

- Client-side crash and correctness fixes (rendering, text, file discovery,
  INI error reporting).
- OpenAL playback, pause and cache behaviour.
- Mod archive compatibility.
- SDL input hints and scroll gating.
- Build identity, CI, QA scripts, the in-app game-data import.
- The DXVK reference-count memory order.

Exclude:

- Anything that turns the memory pool on or lint off.
- Any import path other than the Storage Access Framework, or any API above 24.
- Simulation and GameLogic changes, including MYSOREZ's alignments to the
  GeneralsOnline PC client. Each would be a determinism decision of its own.
- Product features: GLES renderer, native touch, online play, language packs,
  60 Hz simulation, the launcher update system, FFmpeg video.
- Other repositories' diaries and release notes.

## Classification Dimensions

- Source: `parent` (tarek369), `sibling` (l3ad3r1), `MYSOREZ`, `mainline`
  (TheSuperHackers pull request).
- Method: `Cherry-pick` (applies as is), `Adapt` (same fix, edited to our
  tree), `Build` (ours; siblings are reference only), `Port` (script or
  workflow).
- Risk to our tree: `Low`, `Medium`, `High`.
- Validation profile: `Host test` (a doctest target in `tests/` that compiles
  the real source with `__ANDROID__`), `Build`, `Menu`, `Skirmish`, `Mod`,
  `Mouse`, `Soak`.

## How Patches Are Brought Over

Sibling commits are applied as patches, never as merges:

1. Export from a scratch clone with
   `git format-patch -1 <sha> --stdout -- <paths>`, leaving out files the item
   does not need (diaries, probes).
2. For a file that mainline moved (message translators, `ControlBar`), rewrite
   the path to our layout first.
3. Apply with `git apply --3way`; when the blob ids are unknown to our
   repository, fall back to `git apply --reject` and resolve by hand.
4. Re-annotate: `GeneralsX @bugfix|@feature <author> <date> <what and why>;
   ported from <repository>@<sha>`.

Scratch clones live outside the worktree. The MYSOREZ clone must be
`--filter=blob:none --no-checkout` with `diff.renames` off; see section 9 of
the comparison report.

## Execution Waves

Waves 1 to 7 are independent of each other and all depend on Wave 0. The order
below is by value per unit of risk.

### Wave 0 - Baseline and Safety Net

Target:

- A clean worktree and a recorded baseline, so each later commit can be
  reverted on its own.

Method:

1. Commit the uncommitted work in focused commits, each needing explicit
   approval: the OpenAL in-use buffer fix with its notes; the pool-off preset
   and Gradle arguments with `GameMemoryNull.cpp`; and, on a branch of the DXVK
   fork, the `GX_VULKAN_LIBRARY` bridge and the `dxvk_memory.h` change, then
   the submodule gitlink here.
2. Point `main` at `origin/main` with
   `git branch --set-upstream-to=origin/main main`. Keep `upstream` for reading.
3. F1: adopt a version scheme. MYSOREZ uses
   `versionCode = major * 10000 + minor * 100 + patch`. Pick our first values
   and record them in `android.md`.
4. Record the baseline on the Lenovo TB322FC and the OnePlus Pad 2: build,
   package, install, APK SHA-256 match, `adb logcat -G 16M`, a three-minute
   menu run and a ten-minute skirmish. Note any existing defect the later
   waves could be blamed for.

Acceptance:

- `git status --short` shows only the two known untracked files.
- Baseline log stored and summarised in `android.md`.

### Wave 1 - Engine Crash and Correctness

Target: A2, A3, A1, A5, A6, A7, E1, A8, A9, A10.

Order and method:

| Step | Item | Method | Risk | Validation |
|---|---|---|---|---|
| 1 | A2 `INIException` copy and catch by reference | Adapt | Low | Host test |
| 2 | A3 log the `ErrorCode`, keep the precise message | Adapt | Low | Host test with a bad-INI fixture |
| 3 | A1 tree-buffer guards | Cherry-pick | Low | Skirmish |
| 4 | A5 glyph raster clamp | Adapt | Low | Menu, Skirmish |
| 5 | A6 sorting renderer chunking | Cherry-pick from mainline | Low | Skirmish with many translucent effects |
| 6 | A7 case-insensitive archive extension | Adapt | Low | Host test with an upper-case archive name |
| 7 | E1 texture aspect limit | Cherry-pick from mainline | Low | Menu, Skirmish |
| 8 | A9 `ReleaseCrash` reason on stderr | Check, then adapt | Low | Forced init failure |
| 9 | A8 fatal-init dialog | Adapt | Low | Forced init failure |
| 10 | A10 null guards, one commit per site | Adapt after a reachability check | Low | Options screen; Online screen |

Notes:

- Steps 1 and 2 go first because every other INI failure on device is easier
  to read once they are in.
- A10: only sites reachable on Android. The Options path is already guarded
  in `W3DDisplay.cpp`; the remaining piece is `Get_Render_Device_Desc` on an
  empty device table.

Acceptance:

- Host tests pass in the linux-builder container.
- `cmake --preset android-vulkan` and
  `cmake --build build/android-vulkan --target z_generals` exit 0.
- A deliberately broken mod INI shows the failing field in logcat and no
  Scudo abort.
- Ten-minute skirmish with no new fatal signal.

### Wave 2 - Game-Data Import and Log Export

Target: F4, F5. This closes the gap `android.md` records under the 2026-07-31
notice: no in-app way to install the retail archives on Android 13 and later.

Method, F4:

1. Decide the data root once, in Java. Native code already tries
   `<external files>/GameData` and then `<files>/GameData`
   (`SDL3Main.cpp:328-368`). `GameActivity` checks only the external root for
   the skirmish script, and the mod importer writes only under the external
   root. Make both use one resolved root.
2. Add a pre-start check: if no `.big` archive exists under the resolved
   root, offer `ACTION_OPEN_DOCUMENT_TREE`.
3. Copy with the existing tree walk (`GameActivity.walkAndCopy` and
   `ModImporter`), into `<files>/GameData`. Do not use
   `DocumentsContract.getDocumentId` on the picked tree.
4. Copy set: the archives listed in the README plus `Data/Scripts` and
   `Data/INI`. Decide on `Data/Movies` from a size measurement, not now.
5. Verify each file against the provider's reported size; delete a truncated
   file; show progress; allow cancel.
6. Report which expected archives are still missing, by name. MYSOREZ's
   `SetupActivity` is the reference for the wording and the list.
7. Every exit path (success, cancel, `ActivityNotFoundException`, failed
   copy) must release the SDL startup gate.

Method, F5: share the engine's capped stderr log through a `FileProvider`
and `ACTION_SEND`. References: MYSOREZ `LogViewerActivity.java`, l3ad3r1
`176e0bf1b`.

Acceptance:

- A fresh install on the Lenovo TB322FC reaches the main menu with no adb
  step for data.
- Cancel and no-picker paths return to a usable screen.
- Lint shows no new findings (the manifest gains a provider).
- Unit test for the copy filter and size check.

### Wave 3 - Input

Target: D1, D2, D3.

| Step | Item | Method | Risk | Validation |
|---|---|---|---|---|
| 1 | D1 two SDL hints | Adapt | Low | Mouse: left, right, wheel; one click per press |
| 2 | D2 edge-scroll gating with a latched mouse flag | Adapt | Low | Mouse: edge scroll works. Touch: tap near the edge does not scroll |
| 3 | D3 cancel the right-button scroll on a destroyed click | Adapt | Low | Touch: long-press cancel, then drag; camera stays put |

Acceptance:

- The existing gesture set (tap, long press, drag, two-finger pan, pinch)
  still works.
- With a Bluetooth or USB mouse: right button gives orders, no inverted
  drag, no double clicks, edge scroll works.

### Wave 4 - Mods

Target: C1, C2, A4, C3.

| Step | Item | Method | Risk | Validation |
|---|---|---|---|---|
| 1 | C1 load `*.gib` after `*.big` from the mod directory | Adapt to the `retailScan` signature | Low to Medium | Host test on archive precedence; Mod: a `.gib` mod |
| 2 | C2 DXT2, DXT3, DXT4 decode | Cherry-pick the `ddsfile.cpp` hunk | Low | Host test comparing decoded blocks with a reference |
| 3 | A4 unknown command token | Decided 2026-11-22: Android-only; applied, inert in `processCommandUI` | Low | Mod with an unknown `Command` value; device |
| 4 | C3 mod archives in subfolders | Checked: the loader asks for subdirectories, but the listing is re-based one level below the scan root; deferred, see `android.md` 11.2 | Low | - |

Notes:

- C1 must keep the BIG precedence sequence (`AGENTS.md` gotcha 2): within a
  mod, `.big` first, then `.gib`, later loads winning.
- C2 is invisible on our Adreno tablets. The host test is the evidence until
  a device without DXT sampling is available.

Acceptance:

- `archive_override_test`, `archive_filter_test`, `archive_wiring_test`,
  `mod_path_test` and `mod_session_test` pass unchanged.
- XenoForce still activates.

### Wave 5 - Audio

Target: B1, B5, B2, B3, B4.

| Step | Item | Method | Risk | Validation |
|---|---|---|---|---|
| 1 | B1 pause and resume; pause on background, resume on foreground | Adapt | Medium | Pause menu, scripted popup, Home and back |
| 2 | B5 stream release only at end of data | Check, then adapt | Low | Music across a map load |
| 3 | B2 least-recently-used eviction | Adapt, without `GX-PERF` logging | Medium | Long skirmish; cache size stays bounded |
| 4 | B3 native `.wav` decode, non-quadratic growth | Adapt | Medium | Skirmish; frame time during first plays |
| 5 | B4 remember names that are not loose files | Adapt, after A7 | Medium | First-play latency |

Notes:

- These files carry the uncommitted OpenAL work; Wave 0 must land first.
- Evidence and rationale: MYSOREZ `AUDIO-DROPOUT-AUDIT.md` and
  `AUDIO-STREAM-STARVATION.md`.

Acceptance:

- No OpenAL errors and no "deleting in-use buffer" lines in a ten-minute
  skirmish with two pause cycles and one background round trip.
- Sound is audible on device (recorded by a person, not a log).

### Wave 6 - Build, CI and QA

Target: F2, F3, F6, F1 (F1 lands in Wave 0).

| Step | Item | Method | Risk | Validation |
|---|---|---|---|---|
| 1 | F3 tombstone symbolizer | Port `scripts/qa/symbolize-android-crash.py` | Low | Run against one captured tombstone |
| 2 | F2 manual Android workflow | Adapt `build-android.yml` | Low | One run on `main` produces a revision-named APK |
| 3 | F6 engine-scoped ASAN and self-contained headers | Cherry-pick both | Low | Configure and build with `RTS_BUILD_OPTION_ASAN=ON` |

Notes:

- F2 keeps lint as a gate. It runs on manual dispatch, caches vcpkg and the
  DXVK build, and names the artifact with the short revision.
- F6 is groundwork only. Upstream reports the NDK r27 ASAN runtime crashing
  at start on its OnePlus Pad, and our README names NDK r27.

Acceptance:

- The CI artifact installs and reaches the main menu.
- Lint findings equal the recorded baseline.

### Wave 7 - DXVK Submodule

Target: G1.

Method:

1. Compare our `dxvk_memory.h` change with MYSOREZ's
   `dxvk-resource-refcount-memory-order.patch`: add the acquire fence before
   delete and relax the increment.
2. Apply the same audit to `DxvkGpuEvent`, `DxvkGpuQuery` and `DxvkEvent`.
3. Commit on the DXVK fork's branch and bump the gitlink.

Acceptance:

- Thirty-minute skirmish with no fatal signal and no Vulkan device loss.

### Wave 8 - Deferred Evaluations

| Item | What would unlock it |
|---|---|
| D4 Quest 3 window-size guard | One device log of the `ANativeWindow` size at our wait point |
| E2 texture reduction fixes | Read: the hunks do not apply to our `textureloader.cpp` (4 of 13, 9 of 14); needs a manual merge and a visual check |
| E3 glyph advance | Side-by-side menu screenshots |
| G2 Mali patch series | A Mali device |

## Decision Gates

1. Commits: the applied items of this plan were committed on 2026-11-23 on the owner's
   approval. The owner's October work is not committed yet.
2. A4: decided 2026-11-22, keep it Android-only. Other platforms keep failing fast.
3. Diagnostics: decided 2026-11-22, permanent failure-only, bounded, tagged logging is
   allowed (AGENTS.md gotcha 7). Author tag for agent-written annotations: `OmO`.
4. Lineage: keep this fork and pick fixes (this plan), or move our distinct work onto
   MYSOREZ. Still open. The second is a separate project: different package name, minSdk
   28, GLES as default, online play.
5. G2: buying or borrowing a Mali device. Still open.

## Work Product Templates

For each item:

1. One commit: `<type>(<scope>): <description>`, body naming the source
   repository and commit and the reason.
2. One `GeneralsX` annotation at the change.
3. A host test where the behaviour can be checked without a device.
4. An `android.md` entry: what was wrong, the root cause, the fix, the
   device evidence (APK SHA-256, scenario, logcat lines).

Host tests run in the linux-builder container:

```bash
docker run --rm \
  -v "/home/rashid/.projects/GeneralsZH-Android:/work" \
  -w /work generalsx/linux-builder \
  ./build/linux64-deploy/tests/android_fallback_test
```

## Stop Conditions

Stop the item and record it in the comparison report when:

- A candidate turns out to need a GameLogic or simulation change.
- A patch does not apply after one adaptation pass.
- A device check regresses against the Wave 0 baseline. Revert that item's
  commit and keep the others.
- An import design starts to depend on anything other than SAF or on an API
  above 24.

## Immediate Next Steps

1. Commit the owner's October work, on explicit approval: the OpenAL in-use buffer fix,
   the pool-off preset and Gradle arguments with `GameMemoryNull.cpp`, and their notes. The
   DXVK submodule part needs a commit on a branch of the DXVK fork that can be pushed before
   the gitlink here can point at it. In `android.md` the owner's two hunks are still unstaged
   next to section 11. Leave the stray untracked files `mod.txt` and
   `generals-mods.md:Zone.Identifier` out of every commit.
2. Record the device baseline (Wave 0, step 4) from a commit that contains everything, then
   run the device checks listed in `android.md` 11.1 against it.
3. Set `main` to track `origin/main`.
4. Draft the F4 data-root change as a design note before any Java edit.

## Success Criteria

The plan is done when:

- Every item in the take, build and align buckets has either landed as one
  commit with its annotation and evidence, or is recorded as stopped with the
  reason.
- The three check items are resolved to take or skip.
- A4 and the lineage gate have an explicit decision.
- A fresh install reaches a skirmish on the Lenovo TB322FC without adb for
  game data, and the baseline defects have not grown.
