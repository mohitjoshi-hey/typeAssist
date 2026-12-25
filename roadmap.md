# typeAssist Roadmap

A small, deterministic typing assistant in C++17. The long-term goal is system-wide desktop support while keeping text-processing logic independent of the operating system.

**Current stage:** Platform-neutral input pipeline complete (`KeyTranslator`, `InputSession`, `InputPlanner`).
**Next step:** Add the Windows keyboard hook and message-loop adapter.

The current repository does **not** contain a completed Windows keyboard hook or Windows input sink. Those components must be implemented and tested on Windows before describing the desktop application as working.

**Architecture direction:**

```text
RawKeyEvent -> KeyTranslator -> KeyEvent -> TextEngine
                                      TextAction -> InputPlanner
                                                  -> WindowsInputSink
```

The Windows-specific components are planned; the core engine, platform-neutral interfaces, and input planner are separate layers.

See [RESEARCH.md](RESEARCH.md) for desk research and [LIMITATIONS.md](LIMITATIONS.md) for known bugs, current constraints, and integration risks.

Legend: `[x]` done, `[ ]` to do

---

## Next tasks

Work top to bottom. Keep each step focused, test it independently, and use one branch and one PR per meaningful change.

| # | Task | Where | Done when |
|---|---|---|---|
| 1 | Implement `KeyTranslator` for the initial ASCII/English input scope | `include/typeassist/platform/`, `src/platform/` | Raw key events map to core `KeyEvent` values with explicit modifier and unsupported-key behavior; tests pass |
| 2 | Implement the platform-neutral input session/router | `include/typeassist/platform/`, `src/platform/` | Translation, engine processing, planning, and native pass-through decisions are coordinated and tested |
| 3 | Define empty-Undo fallback and unsafe-Undo behavior at the session layer | Platform session/router | Empty history can pass native Ctrl+Z through; unsafe engine Undo is handled deliberately; tests cover both |
| 4 | Add Windows keyboard hook and message-loop adapter | `src/windows/` | Hook callback stays short, input is queued safely, and pause/resume works on Windows |
| 5 | Add Windows character resolution and input sink | `src/windows/` | Supported input can be translated and injected without recursion; partial failures are handled |
| 6 | Add initial application allowlist and pause/resume control | Windows integration | Only allowlisted applications are affected; unsupported contexts pass through |
| 7 | Handle selection, mouse clicks, focus changes, and password controls | Windows integration | Tracking resets or corrections are disabled when context is unsuitable |
| 8 | Test in real Windows applications | Windows test plan | Sustained typing and correction tests pass in Notepad and selected browsers/editors |
| 9 | Harden reliability and compatibility | Windows integration | Hook health, injected input, modifier state, elevation, and failure cases are documented and tested |
| 10 | Prepare a usable desktop experience | Windows application layer | Pause, quit, and application controls work without a console window |

## Phase 0: Setup and architecture

- [x] Decide architecture (input layer -> text engine -> action layer)
- [x] Create GitHub repository `typeAssist`
- [x] Write `CMakeLists.txt` (core library and demo executable)
- [x] Add placeholder `src/` files so the project builds
- [x] [PR #5](https://github.com/mohitjoshi-hey/typeAssist/pull/5) Add `README.md`
- [x] First commit: project builds successfully

## Phase 1: Core engine (no Windows, no AI)

### Core types

- [x] `KeyEvent`, `KeyType` (declared in `TextEngine.h`)
- [x] `TextAction`, `ActionType` (declared in `TextEngine.h`)
- [x] `TextState` (what the engine remembers)
- [x] `TextEngine::process()` (capitalization, punctuation spacing, Backspace, abbreviations, decimals, Enter, links, domains, file extensions, emails, versions, initials, dotted abbreviations, code detection, and cursor navigation)

### Rules and regression tests

- [x] Capitalize first letter after `.`, `!`, and `?`
- [x] Punctuation spacing for `,` and `;`
- [x] Punctuation spacing for `.`, `!`, and `?` with token protection
- [x] [PR #13](https://github.com/mohitjoshi-hey/typeAssist/pull/13) Backspace/editing behavior and bounded text history
- [x] [PR #1](https://github.com/mohitjoshi-hey/typeAssist/pull/1) Abbreviation and decimal handling
- [x] [PR #9](https://github.com/mohitjoshi-hey/typeAssist/pull/9) Multi-part numbers, versions, punctuation spacing, and token protection
- [x] [PR #7](https://github.com/mohitjoshi-hey/typeAssist/pull/7) [PR #9](https://github.com/mohitjoshi-hey/typeAssist/pull/9) URL protection
- [x] [PR #11](https://github.com/mohitjoshi-hey/typeAssist/pull/11) Initials, dotted abbreviations, and code-aware detection
- [x] [PR #2](https://github.com/mohitjoshi-hey/typeAssist/pull/2) Capitalization after Enter
- [x] [PR #14](https://github.com/mohitjoshi-hey/typeAssist/pull/14) Cursor movement and mid-text editing history
- [x] Bounded transactional Undo journal for typing, Space, Enter, automatic replacements, and Backspace; navigation invalidates the journal; no Redo

## Phase 2: Platform-neutral and Windows integration

- [x] Add platform-neutral raw keyboard event and input-plan types
- [x] Add platform interfaces for character resolution, input execution, and text context
- [x] Add `InputPlanner` mapping `TextAction` to `HookDecision`
- [x] Implement `KeyTranslator`
- [x] Implement the platform-neutral input session/router
- [ ] Implement Windows keyboard hook and message loop
- [ ] Implement Windows input sink and character resolver
- [ ] Add application allowlisting and pause/resume
- [ ] Handle selection, focus changes, password controls, and unsupported input
- [ ] Test on actual Windows applications

## Phase 3: Reliability and user trust

- [ ] Handle hook health and injection failures
- [ ] Ensure injected events cannot recursively trigger corrections
- [ ] Define safe behavior for elevated applications and unsupported controls
- [ ] Add clear pause/status feedback
- [ ] Validate privacy behavior and document exactly what text is retained

## Phase 4: Release preparation

- [ ] Choose and add an open-source license
- [ ] Add CI for supported builds and tests
- [ ] Test with five users and record corrections they revert
- [ ] Add a screen recording of real Windows use
- [ ] Build release artifacts through CI
- [ ] Investigate code signing and eligibility
- [ ] Add beginner-friendly contribution issues

## Later ideas (not committed)

- [ ] Per-application enable/disable profiles
- [ ] Customizable rules and dictionary
- [ ] Instant revert and learning from repeated reversions
- [ ] Per-app Enter behavior for chat applications
- [ ] Quote-aware and bracket-aware capitalization
- [ ] Text snippets and offline spelling assistance
- [ ] Linux and macOS adapters
- [ ] Text Services Framework instead of a low-level hook (research first)
- [ ] Optional AI assistance, off by default, with a preview of what text would be sent

---

## Changelog

| Date | Update |
|---|---|
| 2026-09-30 | Repository created, architecture decided, and `CMakeLists.txt` written |
| 2026-10-01 | Project builds with MSVC and CMake; placeholder `TextEngine` committed (`ca8bd27`) |
| 2026-10-03 | Capitalization, comma/semicolon spacing, and first 12 tests |
| 2026-10-04 | Backspace history; 19 tests |
| 2026-10-04 | Abbreviation and decimal rules; 28 tests |
| 2026-10-06 | Capitalization after Enter; 34 tests |
| 2026-10-06 | Sentence-ending spacing and link detection; 42 tests |
| 2026-10-10 | Intelligent punctuation spacing and token protection; 86 tests |
| 2026-10-19 | Initials, dotted abbreviations, and code protection; 117 tests |
| 2026-10-24 | History preservation fixes; 124 tests |
| 2026-10-28 | Cursor movement and mid-text editing history; 133 tests |
| 2026-12-12 | Transactional Undo journal and boundary coverage; 193 core checks |
| 2026-12-12 | Platform-neutral `InputPlanner`; 18 planner checks and 193 core checks reported passing |
| 2026-12-25 | Added research notes and a consolidated known-bugs/limitations register; clarified that Windows integration remains unimplemented |
| 2026-12-25 | Implemented platform-neutral `KeyTranslator` with focused unit tests |
| 2026-12-25 | Implemented `InputSession` with Undo pass-through/consume handling and focused unit tests |
