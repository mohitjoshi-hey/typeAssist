# Known bugs and limitations

**Review snapshot:** 2026-12-26, `origin/main` at `8ef5993` (includes the Windows adapter and GitHub Actions CI). All 5 platform-neutral test suites pass locally on Linux via CMake/CTest. CI (`.github/workflows/ci.yml`) builds and runs CTest on Ubuntu (`ubuntu-latest`, 5 suites) and Windows (`windows-latest`, all 8 suites including the 3 Windows adapter suites); the run for `8ef5993` passed on both. Real Windows desktop/application runtime testing remains pending; CI test execution does not validate live keyboard interception or injection in desktop apps.

Priority meanings:

- **P1:** Fix before real-world use.
- **P2:** Fix before a public release.
- **P3:** Lower priority; address when practical.

The bug table describes observed or suspected engine behavior. Platform integration risks are separated below because neither desktop adapter is runtime-validated.

## Engine bugs

| ID | Priority | Input / condition | Observed result | Cause or note | Status |
|---|---|---|---|---|---|
| B1 | P1 | `open the file. then go` | `then` stays lowercase | Code-word detection blocks a sentence boundary | Open: still fails on `main` |
| B2 | P1 | `i said no. he left` | `he` stays lowercase | `no` was treated as an abbreviation | Open: still fails on `main` |
| B3 | P2 | `i think i'm right` | `i'm` stays lowercase | No general pronoun rule; `i` + Space is handled separately | Open |
| B4 | P1 | `hi.can you` | No space is inserted after the period | `c` can be mistaken for a file extension | Open |
| B5 | P2 | `at 5.then`, `here.in the room` | No space is added | Digit and domain-ending heuristics | Open |
| B6 | P3 | `done.so what` | `Done. so what` | The period path does not capitalize the next word in this case | Open |
| B7 | P1 | Home on line 2 (suspected from code review) | Engine position may be treated as the start of all text | Lines are not tracked independently | Needs reproduction |
| B8 | P2 | `iPhone is new` | `IPhone` | Mixed-case names are not preserved by the capitalization rule | Open |
| B9 | P2 | `npm install` | `Npm` | Commands can look like sentence starts | Consider a code/terminal profile |
| B10 | P3 | `a ,b` | `A , b` | Existing whitespace before a comma is retained | Open |
| B11 | P1 | `hi!ok. bye` | `Hi!ok. bye` | Period handling previously removed the space inserted after `!` | Open: still fails on `main` |

B1, B2 and B11 were listed as fixed earlier, but those fixes are not in `main`.

## Input session and adapter bugs

"Reproduced" means run against `InputSession` with a stand-in character resolver, not on a real desktop.

| ID | P | Action | What happens | Cause | Found by |
|---|---|---|---|---|---|
| A1 | P1 | Type `hello`, press Ctrl+Z | One character is deleted; the app's own undo never runs | `InputSession` handles Undo whenever history exists | Reproduced |
| A2 | P1 | `ok.`, Shift+Space, `x` | Engine misses the space, so `x` stays lowercase | `KeyTranslator` drops Shift+Space; Enter, Backspace and arrows are dropped the same way | Reproduced (Space) |
| A3 | P1 | `hi,`, paste (Ctrl+V), `a` | A space is inserted before `a`, after the pasted text | Shortcuts do not reset the session | Reproduced |
| A4 | P1 | Tab, Delete, Escape, click, window switch | Engine history no longer matches the screen | No reset on these (see W8) | Code |
| A5 | P2 | Type with Caps Lock on | Engine reads the wrong letter case | Resolver sets Shift but not the Caps Lock toggle | Code |
| A6 | P2 | Pause and resume mid-sentence | Next letter is capitalized | A reset engine starts with `capitalizeNext` on | Reproduced (`reset()`) |
| A7 | P2 | Dead keys, or a different layout per app | Dead keys may break; wrong characters possible | `ToUnicodeEx` uses flags `0` and the hook thread's layout | Code |

## Engine limitations

- English and ASCII-oriented text handling; full Unicode code-point support is not implemented.
- No complete handling for forward Delete, Tab, Escape, or selection events in the current core event model. Without observing those edits, tracked text can drift from the application.
- Recent text history is bounded to 256 characters.
- Undo history is bounded to 64 edits; Redo is not implemented.
- Word and abbreviation lists are fixed in source code.
- Undo currently depends on the tracked cursor position and invalidates its journal on navigation.
- The core engine does not itself know whether the focused control is a password field or whether the application has changed text independently.

## Platform-neutral core status

Verified against the current source tree:

- `TextEngine` (`src/TextEngine.cpp`, `include/typeassist/TextEngine.h`).
- `InputPlanner` (`src/platform/InputPlanner.cpp`).
- `KeyTranslator` (`src/platform/KeyTranslator.cpp`).
- `InputSession` (`src/platform/InputSession.cpp`), including `InputSession::reset()`.
- Platform interfaces and raw event/plan types (`include/typeassist/platform/`).

All 5 platform-neutral tests pass locally through CMake/CTest and run in CI on Ubuntu and Windows. Those tests use fake resolvers/sinks and verify engine and session logic only. **They do not validate keyboard interception, input injection, ordering in a real desktop pipeline, or any OS integration.**

## Windows integration risks

**Scope note:** The Windows adapter source exists under `include/typeassist/windows/` and `src/windows/`: keyboard hook, message loop, ASCII character resolver, and `SendInput` input sink. It has been cross-compiled, and CI builds and runs its 3 Windows adapter test suites with fakes/unit harnesses, but **actual interactive Windows desktop/application runtime testing is still pending**. Application allowlisting, password/context detection, focus/selection tracking, and user-facing controls remain unimplemented. Treat the Windows integration as incomplete and not usable yet.

Implementation notes verified in the current source:

- `WindowsKeyboardHook` installs a `WH_KEYBOARD_LL` hook on a dedicated `WindowsMessageLoop` thread and starts paused/disabled.
- `enable`/`resume` reset `InputSession` state before processing resumes; `pause` disables processing while the hook remains installed; `stop` unhooks on the loop thread and stops the pump.
- Hook callback exceptions are caught and do not escape into Windows. No exception escapes the C callback.
- Replacement plans execute **synchronously via `SendInput` inside the hook callback** before the callback returns, preserving input ordering. On a non-empty plan failure, processing is disabled, failure state is recorded, and the session is reset. The original swallowed key is not replayed.
- Injected events are ignored by checking `LLKHF_INJECTED`, `LLKHF_LOWER_IL_INJECTED`, and the typeAssist `dwExtraInfo` marker.
- `WindowsCharacterResolver` uses `ToUnicodeEx` with explicit Shift state and accepts only a single printable ASCII character (`0x20`–`0x7E`). Dead keys (`-1`), no translation (`0`), multi-character/IME results, control characters, non-ASCII output, and Ctrl/Alt/Win combinations are rejected.
- `WindowsInputSink` supports `Backspace`, `UnicodeText` (printable ASCII only), and virtual key down/up steps, marking every generated `INPUT` with the typeAssist `dwExtraInfo` value. It compares the `SendInput` return count with the requested count to detect partial failure.

| ID | Priority | Risk to investigate | Basis | Current status |
|---|---|---|---|---|
| W1 | P1 | A slow low-level hook callback may exceed `LowLevelHooksTimeout`; Windows then passes the key on and may silently remove the hook without notifying the application | [Microsoft: LowLevelKeyboardProc](https://learn.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc) | Open; runtime timing and hook removal untested |
| W2 | P1 | Synchronous `SendInput` execution inside the low-level hook callback may make the callback too slow and cause deferred input or hook removal; asynchronous alternatives must still preserve strict ordering | Current implementation; [Microsoft: SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput) | Open; ordering and callback responsiveness need Windows measurement |
| W3 | P1 | Password fields, including browser password controls, may not be detected; typed content could be processed in sensitive controls | Prototype review; UI Automation `IsPassword` exists but is not integrated | Open; no password/context protection implemented |
| W4 | P2 | Unsigned executables may trigger operating-system or security-product warnings | General release/distribution risk | Open |
| W5 | P2 | Injected input may interact with physically held modifier keys or tracked modifier state incorrectly; `SendInput` does not reset existing keyboard state | [Microsoft: SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput); current explicit modifier tracking | Open; modifier correctness needs Windows testing |
| W6 | P1 | Elevated target applications may block injected input under UIPI; if the original key was swallowed, input could be lost, and `SendInput` failure may not identify UIPI | [Microsoft: SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput) | Open; requires testing at different integrity levels |
| W7 | P3 | Dead keys, IMEs, non-ASCII keyboard layouts, and keyboard-layout variations are unsupported or unverified | Current ASCII-only resolver scope | Open; layout behavior needs Windows testing |
| W8 | P1 | Focus changes, selection changes, and mouse interactions are not tracked; engine state can drift and replacements can affect the wrong text | Core event model and current Windows adapter review | Open |
| W9 | P1 | Partial `SendInput` failure after swallowing a key can lose or partially apply input; there is no rollback, and injection failure reporting is limited to disabling the hook and setting `hasFailed()` | Current `WindowsInputSink`/`WindowsKeyboardHook` implementation | Open; failure behavior needs Windows testing |
| W10 | P1 | There is no application allowlisting or user-facing enable/pause/resume/quit control/status application | Current repository implementation | Open |

Do not mark any Windows risk resolved until the corresponding behavior has been tested on actual Windows systems.

## Ubuntu/Linux integration risks

**Scope note:** Linux integration has **not been implemented yet**. There are no Linux-specific adapter headers or sources, no Linux CMake targets, and no Linux adapter tests in the current repository. The Ubuntu prototype is the immediate priority, but all Linux tasks remain to be done and no compatibility claims are made.

| ID | Priority | Unresolved risk or requirement | Basis | Current status |
|---|---|---|---|---|
| L1 | P1 | Desktop-session compatibility is unknown across X11, Wayland, and XWayland; interception and injection mechanisms may behave differently per compositor and session type | No Linux implementation; Wayland compositor input model | Open; needs experiments on target Ubuntu sessions |
| L2 | P1 | evdev interception may require exclusive grab (`EVIOCGRAB`), which affects other consumers of the physical device if not handled carefully | No Linux implementation; kernel input subsystem semantics | Open |
| L3 | P1 | uinput injection creates a virtual input device and must deliver ordered events accepted by the focused application | No Linux implementation; kernel uinput interface | Open |
| L4 | P1 | Access to `/dev/input/event*` and `/dev/uinput` requires device permissions, udev rules, or elevated privileges; a safe consent/permission model is undecided | No Linux implementation; kernel/udev permission handling | Open |
| L5 | P1 | Injected-event recursion prevention is not implemented; the Linux input event interface has no direct equivalent of Windows `dwExtraInfo`, so virtual-device identity and/or state tracking must be designed and verified | No Linux implementation; kernel `input_event` structure | Open |
| L6 | P1 | Safe enable/disable and shutdown are not implemented; the keyboard grab and virtual uinput device must always be released on normal exit, errors, and as far as practical on abnormal termination | No Linux implementation | Open |
| L7 | P1 | Real application compatibility and Linux runtime testing have not been performed | No Linux implementation or runtime environment | Open |
| L8 | P1 | Privacy: typed content must not be stored or transmitted; any future logging, crash reporting, or telemetry must exclude typed text, while in-memory state tracking remains bounded and local | Project privacy requirement | Open; enforce in Linux prototype design |

## Project gaps

| ID | P | Gap | Status |
|---|---|---|---|
| G1 | P1 | No program starts the Windows hook; there is nothing to run | Open |
| G2 | P2 | No `LICENSE` file, so others have no right to reuse the code | Open |
| G3 | P2 | GitHub Actions CI (`.github/workflows/ci.yml`) builds and tests Ubuntu (`ubuntu-latest`) and Windows (`windows-latest`) with CMake/CTest | Resolved |
| G4 | P3 | `README.md` still says the Windows code is not merged | Open |

## Adding a bug

Add a new row with:

1. A unique ID.
2. Exact keys or input sequence.
3. The observed result.
4. The expected result.
5. A priority and reproducible test case.

Fix each bug with a regression test, then update or remove its row when the fix is verified.