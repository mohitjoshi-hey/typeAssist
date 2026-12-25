# Known bugs and limitations

**Review snapshot:** 2026-12-25, reported against `main` at `dc52dc3`. Re-check this baseline before using the table as a release gate.

Priority meanings:

- **P1:** Fix before real-world use.
- **P2:** Fix before a public release.
- **P3:** Lower priority; address when practical.

The bug table describes observed or suspected engine behavior. Windows risks are separated below because the Windows integration is not part of the currently implemented platform-neutral foundation.

## Engine bugs

| ID | Priority | Input / condition | Observed result | Cause or note | Status |
|---|---|---|---|---|---|
| B1 | P1 | `open the file. then go` | `then` stays lowercase | Code-word detection blocks a sentence boundary | Fixed |
| B2 | P1 | `i said no. he left` | `he` stays lowercase | `no` was treated as an abbreviation | Fixed |
| B3 | P2 | `i think i'm right` | `i'm` stays lowercase | No general pronoun rule; `i` + Space is handled separately | Open |
| B4 | P1 | `hi.can you` | No space is inserted after the period | `c` can be mistaken for a file extension | Open |
| B5 | P2 | `at 5.then`, `here.in the room` | No space is added | Digit and domain-ending heuristics | Open |
| B6 | P3 | `done.so what` | `Done. so what` | The period path does not capitalize the next word in this case | Open |
| B7 | P1 | Home on line 2 (suspected from code review) | Engine position may be treated as the start of all text | Lines are not tracked independently | Needs reproduction |
| B8 | P2 | `iPhone is new` | `IPhone` | Mixed-case names are not preserved by the capitalization rule | Open |
| B9 | P2 | `npm install` | `Npm` | Commands can look like sentence starts | Consider a code/terminal profile |
| B10 | P3 | `a ,b` | `A , b` | Existing whitespace before a comma is retained | Open |
| B11 | P1 | `hi!ok. bye` | `Hi!ok. bye` | Period handling previously removed the space inserted after `!` | Fixed |

“Fixed” means the supplied review notes report a fix; retain regression tests for these cases.

## Engine limitations

- English and ASCII-oriented text handling; full Unicode code-point support is not implemented.
- No complete handling for forward Delete, Tab, Escape, or selection events in the current core event model. Without observing those edits, tracked text can drift from the application.
- Recent text history is bounded to 256 characters.
- Undo history is bounded to 64 edits; Redo is not implemented.
- Word and abbreviation lists are fixed in source code.
- Undo currently depends on the tracked cursor position and invalidates its journal on navigation.
- The core engine does not itself know whether the focused control is a password field or whether the application has changed text independently.

## Windows integration risks

**Scope note:** The following risks were identified from an unmerged prototype/archive and design research. They are not a description of a completed Windows adapter in the current repository. The current merged work provides platform-neutral types and input planning; the actual Windows hook and input sink still need to be implemented and tested.

| ID | Priority | Risk to investigate | Basis |
|---|---|---|---|
| W1 | P1 | A slow low-level hook callback may be silently removed without the application noticing | [Microsoft: LowLevelKeyboardProc](https://learn.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc) |
| W2 | P1 | Process lookup or input injection performed inside the hook callback could make it too slow | Prototype review; verify against the implementation before reuse |
| W3 | P1 | Password fields, including browser password controls, may not be detected | Prototype review; requires UI Automation and application testing |
| W4 | P2 | Unsigned executables may trigger operating-system or security-product warnings | General release/distribution risk |
| W5 | P2 | Injected input may be affected by held modifier keys such as Shift | [win-text-inject](https://docs.rs/crate/win-text-inject/latest) |
| W6 | P1 | Elevated target applications may block injected input; if the original key was swallowed, input could be lost | Prototype/research concern; requires testing at different integrity levels |
| W7 | P3 | Dead keys, IMEs, and non-ASCII keyboard layouts may not be supported by an initial ASCII-only adapter | Current implementation scope |

Do not mark any Windows risk resolved until the corresponding adapter exists and has been tested on actual Windows systems.

## Adding a bug

Add a new row with:

1. A unique ID.
2. Exact keys or input sequence.
3. The observed result.
4. The expected result.
5. A priority and reproducible test case.

Fix each bug with a regression test, then update or remove its row when the fix is verified.
