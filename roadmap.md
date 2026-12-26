# typeAssist Roadmap

A small, deterministic typing assistant in C++17. The long-term goal is system-wide desktop support while keeping text-processing logic independent of the operating system.

## Current status

- The platform-neutral core is implemented and tested.
- The Windows adapter is implemented; CI builds it and runs its automated tests on Windows, but real desktop/application runtime testing is still pending.
- Ubuntu-specific keyboard interception, input injection, and application launcher are not implemented yet.
- The immediate priority is a minimal, usable Ubuntu testing prototype.
- Windows development continues in parallel.
- Neither desktop application is fully usable yet.

**Immediate next milestone: fix the shared bugs (Phase 2b), then build and launch a minimal Ubuntu prototype so real-world typing tests can begin.**

## Parallel development on Ubuntu and Windows

Ubuntu and Windows development proceed in parallel and share the same platform-neutral core engine. Linux-specific and Windows-specific code must stay outside the shared core and must not depend on each other.

```text
RawKeyEvent -> KeyTranslator -> InputSession -> TextEngine -> InputPlanner -> HookDecision
```

Platform-specific adapters handle keyboard interception (producing `RawKeyEvent`) and input injection (executing the planned `InputPlan`). The core engine and `InputSession` remain shared between platforms.

See [RESEARCH.md](RESEARCH.md) for desk research and [LIMITATIONS.md](LIMITATIONS.md) for known bugs, current constraints, and integration risks.

Legend: `[x]` done, `[ ]` to do

---

## Phase 0: Setup and architecture

- [x] Decide architecture (input layer -> text engine -> action layer)
- [x] Create GitHub repository `typeAssist`
- [x] Write `CMakeLists.txt` (core library and demo executable)
- [x] Add placeholder `src/` files so the project builds
- [x] [PR #5](https://github.com/mohitjoshi-hey/typeAssist/pull/5) Add `README.md`
- [x] First commit: project builds successfully

## Phase 1: Core engine (platform-neutral, no AI)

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

## Phase 2: Platform-neutral core and Windows adapter

- [x] Add platform-neutral raw keyboard event and input-plan types
- [x] Add platform interfaces for character resolution, input execution, and text context
- [x] Add `InputPlanner` mapping `TextAction` to `HookDecision`
- [x] Implement `KeyTranslator`
- [x] Implement the platform-neutral input session/router
- [x] Implement `InputSession::reset()` for safe pause/resume state clearing
- [x] Implement Windows keyboard hook and message loop
- [x] Implement Windows input sink and character resolver
- [ ] Complete Windows runtime testing (CI builds and runs the adapter tests on Windows; real desktop/application runtime verification pending)
- [ ] Add Windows application allowlisting and user-facing enable/pause/resume/quit controls
- [ ] Handle Windows selection changes, focus changes, password controls, and unsupported input
- [ ] Harden Windows reliability, injection failure handling, and hook health

## Phase 2b: Fix shared bugs first

These live in the shared core and session, so an Ubuntu adapter would inherit them. IDs are in [LIMITATIONS.md](LIMITATIONS.md). Add a failing test for each first.

- [ ] `A1` Let Ctrl+Z through to the application and reset the session
- [ ] `A2` Treat Shift+Space, Shift+Enter, Shift+Backspace as normal keys; reset on Shift+arrows
- [ ] `A3`, `A4` Reset on shortcuts, Tab, Delete, Escape
- [ ] `A6` A reset session must not capitalize the next letter
- [ ] `B1`, `B2`, `B11` Sentence-end fixes
- [ ] `G2` Add `LICENSE`
- [x] `G3` Add CI (GitHub Actions builds and tests Ubuntu and Windows)

## Phase 3: Minimal Ubuntu prototype — immediate priority

Work through these tasks in order. All planned Ubuntu work is still to do.

- [ ] Inspect Ubuntu input-device and desktop-session compatibility
- [ ] Spike an IBus engine and compare it with evdev before choosing (the evdev/uinput tasks below apply only if evdev wins)
- [ ] Implement `LinuxKeyboardHook` using an appropriate Linux input API, investigating evdev
- [ ] Implement `LinuxCharacterResolver` for the initial printable ASCII scope
- [ ] Implement `LinuxInputSink` using uinput where appropriate
- [ ] Connect the Linux adapter to the existing `InputSession`
- [ ] Implement injected-input recursion prevention
- [ ] Add safe enable/disable and shutdown behavior
- [ ] Add a minimal application launcher
- [ ] Add basic status and error feedback
- [ ] Add conditional Linux CMake targets
- [ ] Add Linux adapter tests
- [ ] Build and launch the prototype on Ubuntu
- [ ] Test capitalization, punctuation, spacing, Backspace, Undo, and pause/resume in real applications

Constraints for the Ubuntu prototype:

- Default disabled; require explicit user consent before intercepting keyboard input.
- Handle device permissions and unsupported desktop environments safely.
- Never store or transmit typed content.
- Never leave the keyboard grabbed after shutdown or errors.
- Keep Linux-specific code separate from the shared core and Windows adapter.
- Do not implement a heavyweight GUI at this stage.
- Do not claim runtime testing until it has actually been performed.

## Phase 4: Windows Alpha

Windows development continues in parallel with the Ubuntu prototype. CI builds and runs the automated Windows test suites; real desktop/application runtime tests remain pending until performed on Windows.

- [ ] Audit synchronous `SendInput` execution inside the low-level hook callback
- [ ] Verify ordering and callback responsiveness
- [ ] Test hook installation, shutdown, and lifecycle
- [ ] Add a `main` program that starts the hook (`G1`)
- [ ] Pass Caps Lock and the foreground layout to the resolver (`A5`, `A7`)
- [ ] Add application allowlisting
- [ ] Investigate reliable password-field protection
- [ ] Add enable, pause, resume, and quit controls
- [ ] Handle focus changes, selection changes, and mouse interactions
- [ ] Test in Notepad and selected browsers/editors
- [ ] Investigate elevated application behavior and UIPI
- [x] Add Windows CI
- [ ] Complete Windows runtime verification

## Phase 5: Cross-platform reliability and user trust

- [ ] Add shared regression tests for both adapters
- [ ] Ensure consistent behavior between Linux and Windows
- [ ] Handle injection failures safely
- [ ] Verify modifier-state correctness
- [ ] Handle unsupported controls safely
- [ ] Add hook health monitoring
- [ ] Validate privacy behavior and document exactly what text is retained
- [ ] Add clear application status and failure feedback
- [ ] Define safe behavior for elevated applications and unsupported controls

## Phase 6: Release preparation

- [ ] Choose and add an open-source license
- [x] Add CI for supported builds and tests (GitHub Actions: Ubuntu and Windows)
- [ ] Test with five users and record corrections they revert
- [ ] Add a screen recording of real Windows and Ubuntu use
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
- [ ] macOS adapter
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
| 2026-12-26 | Implemented Windows keyboard hook, message loop, ASCII character resolver, input sink, and conditional Windows build/tests; cross-compiled but not runtime-tested on Windows |
| 2026-12-26 | Revised development direction: develop a minimal Ubuntu prototype alongside Windows development, sharing the platform-neutral core engine; Ubuntu prototype is the immediate priority while Windows Alpha work continues in parallel |