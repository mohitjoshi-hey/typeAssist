#pragma once

#include <cstddef>
#include <deque>
#include <string>
#include <vector>

enum class KeyType {
    Character,
    Space,
    Backspace,
    Enter,
    ArrowLeft,
    ArrowRight,
    ArrowUp,
    ArrowDown,
    Home,
    End,
    Undo
};

struct KeyEvent {
    KeyType type;
    char character = '\0';
};

enum class ActionType {
    PassThrough,
    Replace,
    Insert,
    Delete,
    None
};

// What the engine wants to happen for one key.
//   PassThrough: let the user's key through untouched.
//   Replace: delete `erase` characters before the cursor, then type `text`
//            instead of the user's key (so `text` includes the key itself when
//            the key is a Space or Enter).
//   Insert: insert `text` at the cursor.
//   Delete: erase `erase` characters before the cursor, typing nothing.
//   None: consume the key; change nothing on screen (used when Undo has no
//         safe action, so the application must not perform an unobserved edit).
struct TextAction {
    ActionType type;
    std::string text;
    std::size_t erase = 0;
};

// What the engine remembers about the text typed so far.
struct TextState {
    bool capitalizeNext = true;// the next letter starts a sentence
    bool spaceNeeded = false;// a letter typed now needs a space before it
    std::string word; // letters of the word being typed (lowercase)
    std::string token;// first characters of the current run of non-space keys
    bool inUrl = false;  // the current token is a link (http://..., www....)
    bool linkChar = false; // the current token contains @ / or \ (email, path, link)
    char prevChar = '\0'; // the previous key in the current token
    bool endPending = false;  // a . ! ? just arrived; a space must follow to confirm it
    bool capBeforeEnd = false;// capitalizeNext as it was before that . ! ?

    // Letters stuck to a . ! ? ("hello.World"): maybe a forgotten space.
    char lastPunct = '\0'; // the . ! ? just before them ('\0' = none)
    bool punctBlocked = false;// it can't be a forgotten space (link, email, number...)
    bool punctEnds = false;// it ended a sentence (false for "Mr.")
    std::string glued; // the letters stuck to it, as typed
    bool gluedSpaced = false;// true if a space was auto-inserted for this glued word
    bool tokenAutoCapitalized = false;// true if first letter was auto-capitalized at start of sentence
};

class TextEngine {
public:
    TextAction process(const KeyEvent& event);
    bool hasUndoHistory() const;

private:
    // One entry per character on screen: the state before that character and
    // the exact character it represents, so Backspace and Undo can restore the
    // text as well as the state.
    struct HistoryEntry {
        TextState state;
        char inserted = '\0';
    };

    // One reversible screen edit. Undo truncates the last `postTailCount`
    // history entries and appends `preTail` again before restoring `stateBefore`.
    struct UndoRecord {
        TextAction inverse;
        TextState stateBefore;
        std::size_t cursorOffsetBefore = 0;
        std::vector<HistoryEntry> preTail;
        std::size_t postTailCount = 0;
    };

    TextAction step(const KeyEvent& event);
    TextAction processCharacter(char ch, std::size_t& charsAdded, std::size_t& charsErased);
    TextAction handleBackspace();
    TextAction handleArrowLeft();
    TextAction handleArrowRight();
    TextAction handleArrowUpDown();
    TextAction handleHome();
    TextAction handleEnd();
    TextAction handleUndo();
    void remember(const TextState& before, char inserted);
    std::vector<HistoryEntry> tailSnapshot(std::size_t count) const;
    std::string erasedText(std::size_t count) const;
    void pushUndo(TextAction inverse, const TextState& before,
                  std::vector<HistoryEntry> preTail, std::size_t postTailCount);
    void clearUndo();

    TextState state_;
    // History is one entry per character on screen.
    std::deque<HistoryEntry> history_;
    std::size_t cursorOffset_ = 0; // 0 = at end of text; >0 = characters from end
    std::deque<UndoRecord> undoStack_;
    static constexpr std::size_t kMaxHistory = 256;
    static constexpr std::size_t kMaxUndo = 64;
};
