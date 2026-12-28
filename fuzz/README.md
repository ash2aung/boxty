# Fuzzing

These programs feed changed copies of real games and messages to the code that reads them, and stop when something breaks. The whole build has AddressSanitizer and UndefinedBehaviorSanitizer on.

| Program | What it feeds | What it runs |
| --- | --- | --- |
| `fuzz_game` | a `.game` file | the parser, then a game with five people |
| `fuzz_json` | a JSON game | the reader, then a game with five people |
| `fuzz_setting` | an uploaded JSON setting, or a server settings file | the two readers |
| `fuzz_messages` | what a few connections send, in order | the whole server, without the network |

An input also fails when it takes too long or too much memory, when an exception gets out of the lobby, or when one of these is no longer true:

- a web page only gets valid JSON
- every seat has a name, and the connection of a seat is connected and belongs to that session
- an uploaded setting has the same value as the JSON it came from

Apple's compiler doesn't come with libFuzzer, so `driver.cpp` does that part: it changes inputs, keeps the ones that reach new code, runs them in a child process so a crash doesn't stop it, and groups failures by where they happen. The targets use libFuzzer's `LLVMFuzzerTestOneInput`.

## Run them

```bash
cmake -S . -B build/fuzz -DENABLE_FUZZERS=ON -DENABLE_FLUTTER_CLIENT=OFF -DENABLE_FTXUI_CLIENT=OFF -DENABLE_NCURSES_CLIENT=OFF
cmake --build build/fuzz -j 8
build/fuzz/bin/fuzz_json -seconds=60 -out=build/fuzz-out/json fuzz/seeds/json resources/specs/*.json
build/fuzz/bin/fuzz_game -seconds=60 -longest=32768 -out=build/fuzz-out/game fuzz/seeds/game resources/specs/*.game
build/fuzz/bin/fuzz_setting -seconds=60 -out=build/fuzz-out/setting fuzz/seeds/setting
build/fuzz/bin/fuzz_messages -seconds=60 -out=build/fuzz-out/messages fuzz/seeds/messages
```

Failing inputs and their reports are saved in `failures` inside the `-out` folder. To run one again, or to make it smaller:

```bash
build/fuzz/bin/fuzz_json build/fuzz-out/json/failures/<name>
build/fuzz/bin/fuzz_json -minimize=build/fuzz-out/json/failures/<name>
```

`SHOW=1` in front of `fuzz_json`, `fuzz_game` or `fuzz_messages` prints everything the server sends.

Every bug that was found has a test in `test/FuzzRegressionTest.cpp`.

## Known limits

- The tree-sitter library can take seconds, or a lot of memory, to recover from more than 100 KB of text that isn't a game. Only the person who runs the server can add game files, so `fuzz_game` stays below 32 KB.
- A game that never waits and sends messages in an endless loop keeps running, up to about 1000 messages at a time, and can show up as "too slow". Other games still get their turn.
