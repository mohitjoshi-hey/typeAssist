<div align="center">

# typeAssist

**Tiny, predictable typing fixes. You decide what it does.**

Capitals and punctuation spacing, written in C++17. No AI model, no network.

[Roadmap](roadmap.md) · [Known limits](LIMITATIONS.md) · [Research](RESEARCH.md)

<img src="assets/hero.svg" alt="hello,world. how are you? becomes Hello, world. How are you?" width="100%">

</div>

> **Early project.** There is no app to download yet. What works today is the text engine and its tests.

## Status

| Feature | State |
|---|---|
| Sentence capitals, `,` `;` `.` `!` `?` spacing | ✅ on `main` |
| Leaves links, emails, file names, versions and much code alone | ✅ on `main` ([exceptions](LIMITATIONS.md)) |
| Abbreviations, decimals, Backspace, cursor keys, Undo | ✅ on `main` |
| Windows keyboard hook, pause key, per-app profiles | 🧩 written, not merged, never run on Windows |
| Instant revert, learning, tray icon | 🔜 planned |

## How it works

<img src="assets/pipeline.svg" alt="Keyboard, hook, TextEngine, InputPlanner, your app" width="100%">

```cpp
TextEngine engine;
TextAction action = engine.process({KeyType::Character, 'h'});
// action: replace the key with "H"
```

The engine has no operating system code, so it can be tested on its own.

## Build and test

```powershell
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
.\build\Debug\typeassist_demo.exe
```

## Where it is going

<img src="assets/roadmap.svg" alt="Engine done, Windows untested, then bug fixes, trust features and release" width="100%">

## Privacy

The engine keeps recent text in memory only. It has no logging and no network code.

## Contributing

Pick a task from the [roadmap](roadmap.md). Each open one says where to change the code and when it is done.