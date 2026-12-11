#include <typeassist/TextEngine.h>

#include <algorithm>
#include <iostream>
#include <string>

using namespace std;

static KeyType keyTypeFor(char c) {
    if (c == ' ') return KeyType::Space;
    if (c == '\b') return KeyType::Backspace;
    if (c == '\n') return KeyType::Enter;
    return KeyType::Character;
}

// Types a string through a fresh engine and returns what the screen shows.
// A '\b' in the input means the user pressed Backspace.
// <Undo> is the undo key.
// <Left>, <Right>, <Up>, <Down>, <Home>, <End> represent cursor keys.
static string simulateTyping(const string& input) {
    TextEngine engine;
    string screen;
    size_t cursor = 0;

    size_t i = 0;
    while (i < input.size()) {
        KeyEvent event{KeyType::Character, '\0'};
        if (input.compare(i, 6, "<Undo>") == 0) {
            event = {KeyType::Undo, '\0'};
            i += 6;
        } else if (input.compare(i, 6, "<Left>") == 0) {
            event = {KeyType::ArrowLeft, '\0'};
            i += 6;
        } else if (input.compare(i, 7, "<Right>") == 0) {
            event = {KeyType::ArrowRight, '\0'};
            i += 7;
        } else if (input.compare(i, 4, "<Up>") == 0) {
            event = {KeyType::ArrowUp, '\0'};
            i += 4;
        } else if (input.compare(i, 6, "<Down>") == 0) {
            event = {KeyType::ArrowDown, '\0'};
            i += 6;
        } else if (input.compare(i, 6, "<Home>") == 0) {
            event = {KeyType::Home, '\0'};
            i += 6;
        } else if (input.compare(i, 5, "<End>") == 0) {
            event = {KeyType::End, '\0'};
            i += 5;
        } else {
            char c = input[i];
            event = {keyTypeFor(c), c};
            ++i;
        }

        TextAction action = engine.process(event);

        if (event.type == KeyType::Backspace) {
            if (cursor > 0 && !screen.empty()) {
                screen.erase(cursor - 1, 1);
                --cursor;
            }
        } else if (event.type == KeyType::ArrowLeft) {
            if (cursor > 0) --cursor;
        } else if (event.type == KeyType::ArrowRight) {
            if (cursor < screen.size()) ++cursor;
        } else if (event.type == KeyType::Home) {
            cursor = 0;
        } else if (event.type == KeyType::End) {
            cursor = screen.size();
        } else if (event.type == KeyType::ArrowUp || event.type == KeyType::ArrowDown) {
            cursor = screen.size();
        } else if (event.type == KeyType::Undo) {
            if (action.type != ActionType::None) {
                size_t eraseCount = min(action.erase, cursor);
                screen.erase(cursor - eraseCount, eraseCount);
                cursor -= eraseCount;
                screen.insert(cursor, action.text);
                cursor += action.text.size();
            }
        } else if (action.type == ActionType::None) {
            // The engine consumed the key; nothing changes on screen.
        } else if (action.type == ActionType::Replace ||
                   action.type == ActionType::Delete ||
                   action.type == ActionType::Insert) {
            size_t eraseCount = min(action.erase, cursor);
            screen.erase(cursor - eraseCount, eraseCount);
            cursor -= eraseCount;
            screen.insert(cursor, action.text);
            cursor += action.text.size();
        } else {
            screen.insert(cursor, 1, event.character);
            ++cursor;
        }
    }
    return screen;
}

static int failures = 0;

// Shows Backspace as <BS> and Enter as <Enter> so output stays on one line.
static string printable(const string& s) {
    string out;
    for (char c : s) {
        if (c == '\b') out += "<BS>";
        else if (c == '\n') out += "<Enter>";
        else out += c;
    }
    return out;
}

static void check(const string& input, const string& expected) {
    const string actual = simulateTyping(input);
    if (actual == expected) {
        cout << "PASS: \"" << printable(input) << "\"\n";
    } else {
        ++failures;
        cout << "FAIL: \"" << printable(input) << "\"\n"
             << "  expected: \"" << printable(expected) << "\"\n"
             << "  actual:   \"" << printable(actual) << "\"\n";
    }
}

int main() {
    // --- Capitalization ---
    check("hello. world",         "Hello. World");
    check("hello! how are you?",  "Hello! How are you?");
    check("hello? yes.",          "Hello? Yes.");
    check("hello world",          "Hello world");
    check("Hello. World",         "Hello. World");
    check("hello... world",       "Hello... World");
    check("hi. ok. fine",         "Hi. Ok. Fine");

    // --- Punctuation spacing ---
    check("hello,world",          "Hello, world");
    check("hello, world",         "Hello, world");
    check("a,b;c",                "A, b; c");
    check("pay 1,000 now",        "Pay 1,000 now");
    check("hi,there. ok,fine",    "Hi, there. Ok, fine");

    // --- Backspace ---
    check("ok.\b the end",        "Ok the end");   // deleted '.', no capital
    check("h\bh",                 "H");            // deleted first letter
    check("a,\bb",                "Ab");           // deleted ',', no space
    check("a,b\bc",               "A, c");         // auto space kept, not doubled
    check("a, \bb",               "A, b");         // deleted the space, re-added
    check("\bhello",              "Hello");        // Backspace with no history
    check("ab\b\bc",              "C");            // several Backspaces

    // --- Abbreviations ---
    check("mr. smith",            "Mr. smith");                // not a sentence end
    check("see dr. jones. he left", "See dr. jones. He left"); // real end still works
    check("mrs\b. smith",         "Mr. smith");    // Backspace restores the word

    // --- Decimal numbers ---
    check("version 3.5 is out",   "Version 3.5 is out");       // not a sentence end
    check("pi is 3.14. ok",       "Pi is 3.14. Ok");           // decimal, then real end
    check("i have 3. then 4",     "I have 3. Then 4");         // "3." really ends it
    check("3.5 apples",           "3.5 apples");               // starts with a number
    check("1,000 items",          "1,000 items");              // digits start a sentence
    check("x 3.5\b\b. y",         "X 3. Y");       // Backspace restores decimal state

    // --- Enter (a new line starts a new sentence) ---
    check("hello\nworld",         "Hello\nWorld");
    check("hi,\nthere",           "Hi,\nThere");
    check("a.\nb",                "A.\nB");
    check("3.5\nx",               "3.5\nX");       // after a decimal number
    check("dr.\nsmith",           "Dr.\nSmith");   // after an abbreviation
    check("ok\n\b next",          "Ok next");      // Backspace undoes the Enter

    // --- Domains, files, emails: a . ! ? needs a space after it to end a sentence ---
    check("visit example.com now",  "Visit example.com now");
    check("open main.cpp",          "Open main.cpp");
    check("mail john@example.com. thanks", "Mail john@example.com. Thanks");
    check("search?q=cats",          "Search?q=cats");
    check("wait...what",            "Wait...what");

    // --- Links: no space is added after a comma inside one ---
    check("see https://a.com/x,y now", "See https://a.com/x,y now");
    check("go to www.a.com, then,fine", "Go to www.a.com, then, fine"); // ends at the space
    check("see http://\b\b,b",      "See http:, b"); // Backspace undoes link detection

    // --- Backspace steps back one character on screen, including inserted spaces ---
    check("a,b\b\bc",               "A, c");         // deleted the auto space too

    // --- A word stuck to ! ? . gets its forgotten space ---
    check("hello!world now",       "Hello! World now");
    check("really?yes sir",        "Really? Yes sir");
    check("i went home.Then i slept.", "I went home. Then i slept.");
    check("mr.Smith left",         "Mr. Smith left");
    check("see dr.Jones now",      "See dr. Jones now");
    check("J.K.Rowling wrote",     "J.K. Rowling wrote");
    check("hi!there\nnext",        "Hi! There\nNext");  // Enter ends the word too
    check("what?!no way",          "What?! No way");

    // --- ...but not for domains, files, links, emails, numbers, code-like words ---
    check("hello.world now",       "Hello. world now");
    check("open Notes.TXT now",    "Open Notes.TXT now");  // file extension
    check("see Node.JS docs",      "See Node.JS docs");
    check("page?id=5 ok",          "Page?id=5 ok");
    check("mail john@example.Com now", "Mail john@example.Com now");
    check("version 3.Beta now",    "Version 3.Beta now");
    check("open .Gitignore now",   "Open .Gitignore now");
    check("see www.Site.Com now",  "See www.Site.Com now");

    // --- Backspace after a forgotten space was fixed ---
    check("hi!there \b\b\b\b\b\b\bx", "Hi! X");        // all the way back to the "!"
    check("hi!there \b\bs now",   "Hi! Thers now");     // no second space added

    // --- Intelligent . ! ? Spacing (Next Feature Specification) ---
    // Sentence spacing
    check("hello.world",           "Hello. world");
    check("hello!world",           "Hello! World");
    check("hello?world",           "Hello? World");
    check("hello!how are you",     "Hello! How are you");
    check("really?yes",            "Really? Yes");

    // Domains
    check("example.com",           "example.com");
    check("example.org",           "example.org");
    check("google.co.in",          "google.co.in");
    check("github.com",            "github.com");
    check("openai.com",            "openai.com");
    check("example.dev",           "example.dev");

    // File names
    check("main.cpp",              "main.cpp");
    check("main.c",                "main.c");
    check("main.h",                "main.h");
    check("program.exe",           "program.exe");
    check("README.md",             "README.md");
    check("file.txt",              "file.txt");
    check("data.json",             "data.json");
    check("config.yaml",           "config.yaml");
    check("script.py",             "script.py");
    check("app.js",                "app.js");
    check("Open main.cpp",         "Open main.cpp");

    // Emails
    check("john@example.com",      "john@example.com");
    check("john.doe@example.com",  "john.doe@example.com");
    check("first.last@company.co.in", "first.last@company.co.in");
    check("Email me at john.doe@example.com", "Email me at john.doe@example.com");

    // Decimals
    check("3.5",                   "3.5");
    check("10.25",                 "10.25");

    // Versions
    check("v1.2.3",                "v1.2.3");
    check("1.0.0",                 "1.0.0");
    check("I am using v1.2.3",     "I am using v1.2.3");

    // URLs
    check("https://example.com",     "https://example.com");
    check("https://example.com/a,b", "https://example.com/a,b");
    check("www.example.com",         "www.example.com");

    // Mixed text
    check("Visit example.com. next sentence", "Visit example.com. Next sentence");

    // --- Initials and Dotted Abbreviations ---
    check("e.g. apples and oranges", "E.g. apples and oranges");
    check("i.e. that is true",       "I.e. that is true");
    check("at 5 p.m. today",         "At 5 p.m. today");
    check("at 8 a.m. tomorrow",      "At 8 a.m. tomorrow");
    check("in the U.S. government",  "In the U.S. government");
    check("apples, etc. and more",   "Apples, etc. and more");
    check("Smith et al. wrote this", "Smith et al. wrote this");
    check("e.g., apples",            "E.g., apples");
    check("i.e., that is",           "I.e., that is");
    check("etc., and so on",         "Etc., and so on");
    check("Washington, D.C. is great", "Washington, D.C. is great");
    check("he has a Ph.D. in math",  "He has a Ph.D. in math");
    check("J. K. Rowling wrote",     "J. K. Rowling wrote");
    check("George R. R. Martin wrote", "George R. R. Martin wrote");
    check("read by J. K. Rowling",   "Read by J. K. Rowling");
    check("e.g.apples",              "E.g. apples");
    check("etc.and more",            "Etc. and more");

    // --- Code Detection (don't "correct" or insert spaces) ---
    check("this.state",              "this.state");
    check("console.log",             "console.log");
    check("my_var.field",            "my_var.field");
    check("items[0].value",          "items[0].value");
    check("std::string.size",        "std::string.size");
    check("ptr->member.val",         "ptr->member.val");
    check("userAccount.balance",     "userAccount.balance");
    check("window.location",         "window.location");
    check("document.title",          "document.title");
    check("obj.method()",            "obj.method()");
    check("obj.getName",             "obj.getName");
    check("res.status(200)",         "res.status(200)");
    check("app.get(\"/api\")",       "app.get(\"/api\")");
    check("Math.max",                "Math.max");

    // --- Backspace after replacement & auto-spacing ---
    check("hello.wo\b\b\bx",         "Hello.x");
    check("hello.world\b\b\b\b\b\bx", "Hello.x");
    check("hello!w\bx",              "Hello! X");
    check("really?yes\b\b\b\bx",     "Really? X");
    check("main.cpp\b\b\b\b\b\b\b\bhello", "Hello");
    check("main.cpp\b\b\bo",         "main.o");
    check("userAccount\b\b\b\b\b\b\b\b\b\b\bhello", "Hello");

    // --- Undo ---
    check("hello<Undo>",                     "Hell");        // undo a typed character
    check("hello<Undo><Undo>",               "Hel");         // repeated undo
    check("h<Undo>",                         "");            // undo the first (auto-capitalized) key
    check("a,b<Undo>",                       "A,");          // undo an auto-inserted space
    check("a,b<Undo><Undo>",                 "A");           // undo the space and the typed letter
    check("a,b<Undo><Undo><Undo>",           "");            // undo back through the comma and first key
    check("hello!world<Undo>",               "Hello! Worl");
    check("hello!world<Undo><Undo><Undo><Undo><Undo>", "Hello!"); // undo a ! spacing correction
    check("hello!world<Undo><Undo><Undo><Undo><Undo><Undo>", "Hello"); // then continue with earlier typing
    check("hello.wo<Undo>",                  "Hello.w");     // undo a . spacing replacement
    check("hello.dea<Undo>",                 "hello.de");    // undo a multi-letter . replacement
    check("hello.dea<Undo>a",                "hello. dea");  // retype after undoing it
    check("hello.dea<Undo><Undo>",           "Hello.d");     // continue through an earlier uncapitalization
    check("main.c<Undo>",                    "Main.");       // undo token uncapitalization
    check("john@<Undo>",                     "John");        // undo email uncapitalization
    check("userA<Undo>",                     "User");        // undo camelCase reconstruction
    check("abc\b<Undo>",                     "Abc");         // undo a Backspace
    check("a\n<Undo>",                       "A");           // undo Enter
    check("<Undo>",                          "");            // empty undo history is safe
    check("hello<Undo><Undo><Undo><Undo><Undo><Undo>", ""); // undo past the beginning
    check("abc<Undo>\b",                     "A");           // Backspace after Undo
    check("abc\b<Undo>\b",                   "Ab");          // Backspace after undoing a Backspace
    check("abc\b<Undo><Undo>",               "Ab");          // undo Backspace, then undo typing
    check("abc\b\b\b\b<Undo>",               "A");           // an empty Backspace keeps the journal
    check("main.c<Undo>c",                   "main.c");      // retyping after Undo works
    check("hello.wo<Undo>o",                 "Hello. wo");   // spacing correction can be re-created
    check("john@<Undo>@",                    "john@");       // email correction can be re-created
    check("abc<Left><Left><Undo>",           "Abc");         // navigation invalidates Undo
    check("abc<Home><Undo>",                 "Abc");         // Home invalidates Undo
    check("abc<Home>X<Undo>",                "XAbc");        // no undo for mid-text edits
    check("abc<Home>X<End>Y<Undo>",          "XAbc");        // Undo works again at the end

    // Empty-journal Undo is consumed, not passed through to the application.
    {
        TextEngine engine;
        const TextAction action = engine.process({KeyType::Undo, '\0'});
        if (action.type == ActionType::None) {
            cout << "PASS: empty Undo returns None\n";
        } else {
            ++failures;
            cout << "FAIL: empty Undo returns None\n";
        }
    }
    check("<Undo>hello",                     "Hello");       // empty Undo preserves fresh capitalization
    check("abc<Undo><Undo><Undo><Undo>hello", "Hello");       // undo past the beginning is a no-op
    check("abc<Left><Undo>",                 "Abc");         // empty Undo after navigation changes nothing
    check("abc<Home><Undo>hello",            "HelloAbc");    // Undo does not edit or reset the screen

    // Backspace restores exactly the character that was on screen.
    check("h\b<Undo>",                       "H");           // auto-capitalized screen character
    check("a\n\b<Undo>",                     "A\n");         // a deleted newline
    check("a,b\b<Undo>",                     "A, b");        // a deleted letter after an auto-space
    check("a,b\b\b<Undo>",                   "A, ");         // a deleted auto-inserted space
    check("hello.wo\b<Undo>",                "Hello. wo");   // after a multi-character correction
    check("main.c\b<Undo>",                  "main.c");      // after an uncapitalization

    // Undo journal is bounded: only the most recent edits can be undone.
    string longTyping(300, 'a');
    string manyUndos;
    for (int i = 0; i < 64; ++i) manyUndos += "<Undo>";
    string longExpected = "A" + string(235, 'a');
    check(longTyping + manyUndos, longExpected);

    // Undo across the 256-entry history cap keeps state, history, and cursor aligned.
    const string prefix(300, 'x');
    const string prefixExpected = "X" + string(299, 'x');
    check(prefix + " hello.wo<Undo>",         prefixExpected + " hello.w");
    check(prefix + " hello.wo<Undo>\b\b\b",   prefixExpected + " hell");
    check(prefix + " hello.wo<Undo>o",        prefixExpected + " hello. wo");
    check(prefix + " hello.dea<Undo><Undo>",  prefixExpected + " hello.d");
    check(prefix + " hi!there<Undo><Undo><Undo><Undo><Undo>", prefixExpected + " hi!");
    check(prefix + " main.c<Undo>",           prefixExpected + " main.");
    check(prefix + "\b\b\b<Undo><Undo><Undo>", prefixExpected);

    // --- Cursor Movement ---
    check("hello,<Left>a",                   "Helloa,");
    check("hello.<Left>a",                   "Helloa.");
    check("abcd<Left>\b",                    "Abd");
    check("abcd<Left>\be",                   "Abed");
    check("abcd<Left><Left>\b",              "Acd");
    check("abcd<Left><Left><Right>\b",       "Abd");
    check("world<Home>hello ",               "Hello World");
    check("hello<Home><End> world",          "Hello world");
    check("hello.<Home>a",                   "AHello.");

    if (failures == 0) {
        cout << "\nAll tests passed.\n";
        return 0;
    }
    cout << "\n" << failures << " test(s) failed.\n";
    return 1;
}