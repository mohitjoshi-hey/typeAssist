# Research notes

**Date:** 2026-12-25  
**Method:** Desk research using documentation and repository pages only. No competing tools were run, and no users were interviewed. The positioning below is a hypothesis, not validated demand.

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

This is a hypothesis, not a proven market need. Validate it with five users before investing heavily in product-specific features.

## Engineering findings

| Finding | Source | Potential action |
|---|---|---|
| Slow low-level keyboard hooks can be silently removed | [Microsoft: LowLevelKeyboardProc](https://learn.microsoft.com/en-us/windows/win32/winmsg/lowlevelkeyboardproc) | Keep hook callbacks short; move substantial work to a separate thread and monitor hook health. |
| Text Services Framework is an alternative route for text input | [win-text-inject](https://docs.rs/crate/win-text-inject/latest) | Study TSF before committing long-term to low-level hooks. |
| Injected input needs a reliable self-identification strategy to avoid processing its own events repeatedly | [win-text-inject](https://docs.rs/crate/win-text-inject/latest) | Design and test an injected-event tag in the Windows adapter. This is not yet implemented in the current platform-neutral layer. |
| Keyboard state queried inside hooks can be unreliable; dead keys need special care | [InputMonitor](https://github.com/sametuca/InputMonitor) | Maintain explicit key state and test multiple keyboard layouts. |
| Password controls can expose a password property through UI Automation | [Microsoft: IsPassword](https://learn.microsoft.com/de-de/dotnet/api/system.windows.automation.automationelement.ispasswordproperty) | Check password-field status when focus changes; fail closed when context is unknown. |
| Free code-signing options exist for some open-source projects | [SignPath](https://signpath.org) | Check eligibility when distributable releases exist. |

These are research findings and design considerations, not claims that the corresponding Windows features have already been implemented.

## README animation

An SVG displayed with an `<img>` element can animate with CSS or SMIL. It cannot run scripts or load external files in the same way as a normal web page. See [Animating an SVG GitHub profile without JavaScript](https://dev.to/pushodev/i-animated-my-github-profile-with-plain-svg-no-javascript-3bb).

The project assets should remain self-contained and respect reduced-motion preferences where animation is used.

## Still unknown

- Whether people want automatic punctuation and capitalization fixes across desktop applications.
- How the eventual keyboard integration behaves in real applications.
- How typeAssist's memory use compares with alternatives; it has not been measured.
- Whether per-application controls are essential to users or merely an implementation preference.

## Validation plan

Before expanding the feature set, test a working Windows build with five users over a short trial. Ask what they keep, what they revert, where corrections are unwanted, and which applications they use. Record observations rather than treating informal interest as proof of demand.
