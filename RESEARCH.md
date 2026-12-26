# Research notes

**Date:** 2026-12-26  
**Method:** Desk research using documentation and repository pages only. No competing tools were run, no experiments were executed, and no users were interviewed. The positioning below is a hypothesis, not validated demand.

**Finding labels used in this document:**

- **[Doc]** Verified documentation fact from the linked external source.
- **[Impl]** Current typeAssist implementation detail verified in this repository.
- **[Rec]** Hypothesis or design recommendation, not yet validated.
- **[Exp]** Unverified behavior that requires experiments on the target platform.

## Alternatives

| Tool | Strength | Lesson for typeAssist |
|---|---|---|
| [Typeahead](https://github.com/SpreadSheets600/Typeahead) | Local spelling, grammar and next-word features; reverts and learning; skips password boxes and terminals | Closest reference point. Do not try to compete on model features. |
| [AutoHotkey](https://textexpander.com/blog/autohotkey-alternatives) | Free, scriptable text replacement on Windows | Power users already have scripting tools; typeAssist should require no scripting. |
| [Espanso](https://openalternative.co/espanso) | Open-source text expansion | Snippets alone are not a strong differentiator. |
| [Harper](https://writewithharper.com/get) | Free, offline grammar tooling under Apache-2.0; desktop integration | Grammar is already well served; avoid building a competing grammar engine without evidence of need. |
| [LanguageTool](https://languagetool.org/windows-desktop) | Writing suggestions across Windows applications | General spelling and grammar suggestions are not the initial focus. |
| Windows autocorrect | Built-in correction with application-dependent support | Spelling alone is not enough to distinguish the project. |

## Positioning hypothesis

typeAssist aims to be **small, deterministic, offline, and controllable per application**.

This is a hypothesis, not a proven market need. Validate it with users before investing heavily in product-specific features.

## Engineering findings

| Finding | Source | Potential action | Current status |
|---|---|---|---|
| Slow low-level keyboard hooks can be silently removed without the application noticing | [Microsoft: LowLevelKeyboardProc](https://learn.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc) | Keep hook callbacks short; move substantial work off the callback and monitor hook health. | **[Doc]** Windows adapter installs a `WH_KEYBOARD_LL` hook, but executes replacement plans synchronously in the callback; hook health monitoring is not implemented. Runtime callback timing is unmeasured. |
| Text Services Framework is an alternative route for text input | [win-text-inject](https://docs.rs/crate/win-text-inject/latest); [Microsoft: Text Services Framework](https://learn.microsoft.com/en-us/windows/win32/tsf/text-services-framework) | Study TSF before committing long-term to low-level hooks. | **[Rec]** TSF remains a long-term research item; current Windows adapter uses a low-level hook. |
| Injected input needs a reliable self-identification strategy to avoid processing its own events repeatedly | [win-text-inject](https://docs.rs/crate/win-text-inject/latest); [Microsoft: KBDLLHOOKSTRUCT](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-kbdllhookstruct) | Design and test an injected-event tag in the Windows adapter. | **[Impl]** Windows adapter ignores `LLKHF_INJECTED`, `LLKHF_LOWER_IL_INJECTED`, and its `dwExtraInfo` tag. Recursive injection is still unverified at runtime. The platform-neutral layer remains unaware of Windows details. |
| Keyboard state queried inside hooks can be unreliable; dead keys need special care | [InputMonitor](https://github.com/sametuca/InputMonitor); [Microsoft: LowLevelKeyboardProc](https://learn.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc) | Maintain explicit key state and test multiple keyboard layouts. | **[Impl]** Adapter tracks modifier state explicitly and rejects dead keys/non-ASCII. **[Exp]** Layout and modifier correctness still require Windows testing. |
| Password controls can expose a password property through UI Automation | [Microsoft: IsPasswordProperty](https://learn.microsoft.com/en-us/dotnet/api/system.windows.automation.automationelement.ispasswordproperty) | Check password-field status when focus changes; fail closed when context is unknown. | **[Impl]** No password/context detection is implemented. |
| Free code-signing options exist for some open-source projects | [SignPath](https://signpath.org) | Check eligibility when distributable releases exist. | **[Rec]** Deferred to release preparation. |

These are research findings and design considerations, not claims that the corresponding Windows features have already been implemented and verified.

## Linux/Ubuntu integration research

Linux integration is **not yet implemented**. The notes below are desk research to guide the minimal Ubuntu prototype; no Linux runtime behavior has been tested.

### evdev and alternative interception approaches

- **[Doc]** `evdev` is the generic Linux input event interface and is described by the kernel as the preferred interface for userspace to consume user input. Devices appear as `/dev/input/event*`; `EV_KEY` reports key press (`1`), release (`0`), and autorepeat (`2`). Source: [Linux kernel: Input introduction](https://docs.kernel.org/input/input.html), [Linux kernel: Input event codes](https://docs.kernel.org/input/event-codes.html).
- **[Doc]** `EVIOCGRAB` gives a handle exclusive access: while a device is grabbed, events are delivered only to the grabbing handle, and events injected by other input handles are ignored. Source: [Linux kernel: Input subsystem](https://docs.kernel.org/driver-api/input.html).
- **[Doc]** `libevdev` wraps evdev ioctls, handles events including `SYN_DROPPED`, and leaves device opening, non-blocking mode, and permissions to the caller. It sits below X/Wayland clients and libinput. Source: [libevdev documentation](https://www.freedesktop.org/software/libevdev/doc/latest/).
- **[Doc]** On X11, the XTEST extension provides limited input synthesis via requests such as `XTestFakeKeyEvent`; the specification states it may be withdrawn by the server and is intended for testing/validation rather than general journaling and playback. Source: [X.Org: XTEST Extension Library](https://www.x.org/releases/X11R7.7/doc/libXtst/xtestlib.html).
- **[Rec]** `LinuxKeyboardHook` should first investigate evdev device discovery and `EVIOCGRAB`, likely using `libevdev` to reduce ioctl complexity, while keeping a fallback design option for X11-only or compositor-specific approaches if evdev proves incompatible with target Ubuntu sessions.
- **[Exp]** Whether grabbing a physical keyboard device via evdev blocks the compositor/X server, causes duplicate or missing events, or disrupts VT switching and desktop shortcuts must be tested. The behavior of `EVIOCGRAB` when multiple keyboards exist and when the process exits unexpectedly also needs verification.
- **[Exp]** XTEST behavior under X11, under XWayland, and under a native Wayland session is unverified and cannot be assumed to generalize across Ubuntu desktop sessions.

### uinput and input injection

- **[Doc]** `uinput` is a kernel module that lets a userspace process create a virtual input device through `/dev/uinput` (or `/dev/input/uinput`), configure it with ioctls such as `UI_DEV_SETUP`, create it with `UI_DEV_CREATE`, emit events, and destroy it with `UI_DEV_DESTROY`. The kernel documentation recommends `libevdev` over direct ioctl use for new software. Source: [Linux kernel: uinput module](https://docs.kernel.org/input/uinput.html).
- **[Rec]** `LinuxInputSink` should use a uinput virtual keyboard for `Backspace`, printable ASCII text, and virtual key steps matching the shared `InputPlan` model. Device creation, event emission, and teardown should be wrapped so teardown runs on all normal and error paths.
- **[Exp]** Whether Ubuntu compositors and common applications accept events from a uinput virtual keyboard as ordinary typing, how the virtual device appears to the user, and whether event ordering/latency is acceptable must be tested. The mapping from shared virtual-key codes to Linux key codes also needs verification.

### Wayland versus X11 compatibility

- **[Doc]** In Wayland, the compositor is the display server and receives kernel input events directly before forwarding them to clients; the core Wayland protocol exposes seat/keyboard events to clients but does not provide a portable global input-injection API in the architecture documentation. Source: [Wayland: Architecture](https://wayland.freedesktop.org/architecture.html), [Wayland protocol specification: `wl_seat`/`wl_keyboard`](https://wayland.freedesktop.org/docs/html/apa.html).
- **[Doc]** libinput deliberately does not handle keyboard layouts and forwards physical key events; layout interpretation belongs to the desktop environment/compositor. Source: [libinput documentation](https://wayland.freedesktop.org/libinput/doc/latest/reporting-bugs.html).
- **[Rec]** Because Ubuntu sessions may run GNOME on Wayland, GNOME on Xorg, or another compositor, the prototype should not depend solely on X11 APIs or on a single compositor-specific virtual-keyboard protocol. Device-level evdev/uinput is the most portable starting hypothesis, but it must be validated against real sessions; keyboard-layout handling must also be resolved.
- **[Exp]** Compatibility with common Ubuntu desktop environments (at minimum the default GNOME session on Wayland and an Xorg session) is unverified. Key mapping, modifier behavior, focus handling, and injection acceptance must be tested per session type.

### Device permissions and safe access

- **[Doc]** The kernel documentation shows evdev nodes under `/dev/input`, and libevdev explicitly leaves file opening and permissions to the caller. Source: [Linux kernel: Input introduction](https://docs.kernel.org/input/input.html), [libevdev documentation](https://www.freedesktop.org/software/libevdev/doc/latest/).
- **[Doc]** `udev` manages device-node permissions and ownership through rule assignments such as `OWNER`, `GROUP`, and `MODE`. Source: [systemd: udev](https://www.freedesktop.org/software/systemd/man/latest/udev.html).
- **[Rec]** The prototype must default to disabled, require explicit user consent before interception, fail closed with a clear message when permissions are missing, and avoid instructing users to run the whole application as root. Any udev rule or group/ACL guidance must be minimal, documented, and tested.
- **[Exp]** Exact permissions for `/dev/input/event*` and `/dev/uinput` on target Ubuntu releases, and whether udev rules/`uaccess` tags work reliably for a desktop application, must be verified experimentally.

### Injected-event recursion prevention

- **[Doc]** A Linux `input_event` carries time, type, code, and value only; there is no per-event field equivalent to Windows `dwExtraInfo`. Source: [Linux kernel: Event interface](https://docs.kernel.org/input/input.html).
- **[Impl]** The current Windows adapter solves this with Windows-specific flags and `dwExtraInfo`; that mechanism cannot be copied directly to Linux.
- **[Rec]** Investigate identifying events from the virtual uinput device (for example by device identity/name/node) and/or maintaining a short-lived record of injected event characteristics so the Linux hook does not process its own output. Consider ignoring the virtual device's event node entirely and verify behavior with multiple physical keyboards.
- **[Exp]** Whether the Linux hook can reliably distinguish uinput-injected events from physical events without losing real input, and whether the compositor re-emits synthetic events in a way that defeats such filtering, is unverified.

### Safe device release during shutdown and failure

- **[Doc]** uinput teardown in the kernel example calls `UI_DEV_DESTROY` and closes the file descriptor; the input subsystem provides a release operation for grabbed devices. Source: [Linux kernel: uinput module](https://docs.kernel.org/input/uinput.html), [Linux kernel: Input subsystem](https://docs.kernel.org/driver-api/input.html).
- **[Rec]** The Linux adapter must release any evdev grab and destroy any uinput device on disable, shutdown, permission errors, initialization failures, and exceptions. "Pause" should stop processing without leaving the keyboard unusable, and the design should prefer avoiding a persistent exclusive grab if an equivalent safe approach exists.
- **[Exp]** Kernel and compositor behavior on process crash, `SIGKILL`, suspend/resume, and device hot-unplug is unverified. Whether closing the file descriptor or destroying the virtual device always restores normal keyboard input in each desktop session must be tested.

### Linux/Ubuntu open experiments

- Inspect the target Ubuntu release's default session(s), input stack, and device permissions.
- Test evdev reading without grab and with `EVIOCGRAB`, including multiple keyboards and hotplug.
- Test uinput virtual keyboard creation, event injection, teardown, and crash recovery.
- Verify whether the hook observes its own injected events and implement/test recursion prevention.
- Test key mapping and capitalization/punctuation/Backspace/Undo behavior in real applications; no compatibility claim is made until then.

### Input method frameworks: an alternative to evdev

- **[Doc]** An IBus engine receives key events and can insert text and delete text around the cursor ([IBus `delete_surrounding_text`](https://valadoc.org/ibus-1.0/IBus.Engine.delete_surrounding_text.html)).
- **[Doc]** Deletion has had real problems under Wayland: [deletions ignored without a following commit](https://github.com/ibus/ibus/issues/2979), and [wrong ordering in some GTK apps](https://github.com/ibus/ibus/issues/2570).
- **[Rec]** Before writing the evdev adapter, build a two-day IBus spike: capitalize after `. ` and add a space after `,`. An input method should need no root access, device grab or uinput, and fits `KeyEvent -> TextEngine -> TextAction`.
- **[Exp]** Test it in a GTK app, a browser and a terminal on your Ubuntu session. Fcitx5 is the other framework to compare.

## Windows implementation follow-up research

### Character translation

- **[Doc]** In `ToUnicodeEx`, the Caps Lock toggle bit matters, and flag bit 2 leaves keyboard state unchanged on Windows 10 1607 and newer ([Microsoft](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-tounicodeex)).
- **[Rec]** Pass the Caps Lock state and that flag, and use the foreground window's layout (bugs A5, A7).

The Windows adapter exists, is cross-compiled, and is built and tested by CI on Windows, but real desktop/application runtime testing remains pending. The following findings guide that testing and future hardening.

### Low-level hook callback responsiveness

- **[Doc]** The system calls `LowLevelKeyboardProc` before the asynchronous key state is updated, so `GetAsyncKeyState` cannot reliably determine the state change from inside the callback. The callback should take less time than the `LowLevelHooksTimeout` registry value; on timeout Windows passes the message to the next hook and, on Windows 7 and later, silently removes the hook with no way for the application to know. Windows 10 version 1709 and later cap the timeout at 1000 ms. Microsoft recommends dedicating a thread for low-level hooks, delegating work, and considering raw input where suitable. Source: [Microsoft: LowLevelKeyboardProc](https://learn.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc).
- **[Impl]** `WindowsKeyboardHook` runs `WH_KEYBOARD_LL` on a dedicated `WindowsMessageLoop` thread. The callback performs modifier tracking, `InputSession::handle`, and (for swallowed keys with a plan) synchronous `WindowsInputSink::execute` before returning. It performs no logging, process lookup, UI Automation, or blocking wait on another thread.
- **[Rec]** Measure callback duration under realistic typing and replacement plans on Windows; keep plans bounded and avoid adding any slow operation to the callback.
- **[Exp]** Actual callback timing, behavior under rapid typing/autorepeat, and whether `SendInput` inside the callback ever causes reentrancy, recursion, dropped keys, or hook timeout/removal must be tested on Windows.

### Synchronous versus asynchronous injection

- **[Doc]** `SendInput` inserts events serially and does not intersperse them with other user input or other `SendInput` calls. It does not reset existing keyboard state, so already-pressed keys can interfere. It returns the number of events inserted; a count lower than requested indicates partial/blocked insertion. It fails when blocked by UIPI, but neither `GetLastError` nor the return value identifies UIPI as the cause. Source: [Microsoft: SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput).
- **[Impl]** The current adapter executes `InputPlan` steps synchronously in the hook callback and returns `1` (swallow) afterward. It compares the `SendInput` count with the requested count; on mismatch it disables processing, sets `hasFailed()`, resets `InputSession`, and does not replay the swallowed key.
- **[Rec]** Preserve strict ordering as a requirement: an asynchronous queue must not allow later physical keystrokes to overtake a pending replacement plan. Any asynchronous design would need explicit ordering/serialization and failure semantics.
- **[Exp]** Compare synchronous and ordering-safe asynchronous designs on Windows for callback latency, ordering, lost/duplicated input, and partial-failure behavior. Verify what applications receive when `SendInput` partially fails after a swallowed key.

### Hook health monitoring

- **[Doc]** Once a low-level hook times out and is silently removed, there is no API notification to the application. Microsoft also documents raw input as a way to monitor keyboard input asynchronously for other threads, though raw input does not provide the same blocking interception behavior. Source: [Microsoft: LowLevelKeyboardProc](https://learn.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc), [Microsoft: Raw Input overview](https://learn.microsoft.com/en-us/windows/win32/inputdev/about-raw-input).
- **[Impl]** The adapter exposes `isRunning()`, `isEnabled()`, and `hasFailed()`, but `hasFailed()` only reflects internal exceptions or `SendInput` failures. It cannot detect a hook silently removed by Windows.
- **[Rec]** Design a health-check or user-visible failure strategy that does not itself slow the hook callback and does not log typed content. Raw input or periodic non-keystroke checks may be candidates, but effectiveness must be evaluated.
- **[Exp]** Simulate a slow callback on Windows to observe hook removal, then evaluate whether any practical monitoring approach detects it and fails safe.

### Password-field detection

- **[Doc]** UI Automation exposes `IsPasswordProperty`, which returns `true` when content is protected; it can be read through the UI Automation client API. Source: [Microsoft: AutomationElement.IsPasswordProperty](https://learn.microsoft.com/en-us/dotnet/api/system.windows.automation.automationelement.ispasswordproperty).
- **[Impl]** The Windows adapter currently has no `ITextContext` implementation and does not inspect focus or password properties.
- **[Rec]** Check password status on focus changes outside the hook callback and fail closed (pass input through unchanged) when context is unknown or password-protected. Combine with allowlisting rather than relying on password detection alone.
- **[Exp]** Verify UI Automation behavior for password fields in browsers, native dialogs, terminals, and elevated applications; latency and availability of the property must be measured before putting it on the input path.

### UIPI and elevated applications

- **[Doc]** `SendInput` is subject to User Interface Privilege Isolation (UIPI): an application can inject input only into applications at an equal or lesser integrity level, and blocked injection may not be identifiable from `GetLastError` or the return value. Microsoft documents that processes with UIAccess can drive higher-integrity windows via `SendInput`; ordinary medium-integrity processes cannot. Source: [Microsoft: SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput), [Microsoft: Windows Integrity Mechanism Design / UIPI](https://learn.microsoft.com/en-us/previous-versions/dotnet/articles/bb625963(v=msdn.10)).
- **[Impl]** No elevation detection or UIPI-specific handling exists. A failed injection is treated generically as sink failure.
- **[Rec]** Detect elevated foreground windows where feasible, skip tampering/swallowing when injection may be blocked, and report a clear status/error. Do not auto-elevate the application or request UIAccess as a casual fix.
- **[Exp]** Test typeAssist at medium, high/elevated, and UIAccess integrity levels against elevated and non-elevated targets, and verify whether swallowed keys can be lost in each scenario.

### Text Services Framework as a possible future alternative

- **[Doc]** TSF is a Windows framework for advanced text input and natural-language technologies; a TSF text service provides features such as keyboard processors and multilingual support, is applicable to Windows XP and later, and targets COM/C++ developers. Source: [Microsoft: Text Services Framework](https://learn.microsoft.com/en-us/windows/win32/tsf/text-services-framework).
- **[Rec]** Keep TSF as a future research option for tighter, context-aware integration; do not replace the low-level hook plan before the Windows Alpha validates real-world behavior and TSF application coverage is understood.
- **[Exp]** Investigate TSF compatibility across target editors/browsers, development cost, and whether it can intercept/modify text safely without the same callback-time constraints. No prototype exists.

### Windows open experiments

- Keep the Windows adapter tests running in CI and add real-desktop runtime tests for injection, ordering, recursion prevention, lifecycle, and hook responsiveness.
- Measure hook callback duration and test hook health under timeout/slow-callback conditions.
- Test password fields, focus/selection/mouse changes, modifier state, keyboard layouts, dead keys, IME, and non-ASCII input.
- Test UIPI/elevation scenarios and partial `SendInput` failures.
- Test in Notepad and selected browsers/editors before making compatibility claims.

## Licensing

- **[Doc]** Without a license, default copyright applies and others may not reproduce, distribute or adapt the code ([GitHub](https://docs.github.com/en/repositories/managing-your-repositorys-settings-and-features/customizing-your-repository/licensing-a-repository)).
- **[Rec]** Add MIT before asking for contributors or sponsors.

## README animation

An SVG displayed with an `<img>` element can animate with CSS or SMIL. It cannot run scripts or load external files in the same way as a normal web page. See [Animating an SVG GitHub profile without JavaScript](https://dev.to/pushodev/i-animated-my-github-profile-with-plain-svg-no-javascript-3bb).

The project assets should remain self-contained and respect reduced-motion preferences where animation is used.

## Still unknown

- Whether people want automatic punctuation and capitalization fixes across desktop applications.
- How the eventual Linux and Windows adapters behave in real applications and desktop sessions.
- Whether device-level Linux interception/injection works consistently across Ubuntu Wayland/X11 sessions and permissions setups.
- Whether Windows synchronous injection remains responsive enough or needs an ordering-safe redesign.
- How typeAssist's memory use compares with alternatives; it has not been measured.
- Whether per-application controls are essential to users or merely an implementation preference.

## Validation plan

Before expanding the feature set, validate the minimal Ubuntu prototype and, in parallel, the Windows Alpha with five users over a short trial once runtime behavior is verified. Ask what they keep, what they revert, where corrections are unwanted, and which applications they use. Record observations rather than treating informal interest as proof of demand. Do not claim runtime compatibility or usability on either platform until tests are actually performed.