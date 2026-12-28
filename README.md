# Boxty

Boxty is a server for party games. Everyone watches one main screen and plays on their own phone,
in a browser. The games are not part of the program: each one is a file that describes its
settings, its data and its rules, so adding a game means writing a file, not C++.

It began as the team project of CMPT 373 at Simon Fraser University in fall 2025, based on the
[Social Gaming project description](https://coursys.sfu.ca/2020fa-cmpt-373-d1/pages/ProjectDescription).

## What it does

- Many sessions run at once, each with its own invite code, owner, players and audience.
- The owner picks a game, fills in its settings and shares the code. Their screen is the main
  screen, and they can play as well.
- Players get messages and questions on their phones: choices, text, numbers in a range and votes.
  Questions can have a time limit.
- A phone that reloads or loses its connection has 60 seconds to come back to the same game.
- Games are written in JSON or in a small language of their own (`.game`). Both have the same rules.
- Mistakes in a game file are found when the server starts, with the line or the rule they are in.
- Text clients can create and play the same games with commands such as `/create` and `/join`.

## Build and run

You need CMake 3.24 or newer, a C++23 compiler, Boost 1.81 or newer, ncurses and Git. The other
libraries are downloaded during the first build. It is developed on macOS with Apple Clang 17:

```sh
brew install cmake boost
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
build/bin/chatserver server.json
```

Then open <http://localhost:4002> on the main screen. The page shows the address and the code that
phones on the same network need.

Run the tests with:

```sh
ctest --test-dir build -j 8
```

The parsers and the server are also fuzzed, see [fuzz/README.md](fuzz/README.md).

The terminal client connects with `build/bin/client-ncurses localhost 4002`. Turn off clients you
don't need with `-DENABLE_FTXUI_CLIENT=OFF` and `-DENABLE_NCURSES_CLIENT=OFF`. The Flutter client is
only built when Flutter is installed.

### Server settings

`server.json` says how the server runs. Every part is optional, and paths are relative to the file.

```json
{
  "port": 4002,
  "page": "webchat.html",
  "games": { "folder": "resources/specs", "files": ["Trivia.json", "HighCard.game"] }
}
```

Without `files`, the server offers every game in the folder. `chatserver <port> <page>` also works,
and offers the games that were copied next to the program.

## Games

| File in `resources/specs` | Game |
| --- | --- |
| `RockPaperScissors.game`, `RockPaperScissors.json` | The example of the project description, in both formats |
| `HighCard.game` | Everyone gets a hand of cards and plays one each round |
| `GuessTheNumber.game` | The closest guess wins |
| `Trivia.json` | Questions from a file that the owner uploads, such as `resources/packs/computing.json` |
| `BestAnswer.json` | Everyone writes an answer, then players and audience vote |

### Writing a game

A JSON game has these parts:

```json
{
  "configuration": {
    "name": "Coin Toss",
    "player count": { "min": 1, "max": 8 },
    "audience": false,
    "setup": { "Rounds": 3 }
  },
  "constants": { "sides": ["Heads", "Tails"] },
  "variables": { "coin": [] },
  "per-player": { "points": 0 },
  "per-audience": {},
  "rules": [
    { "rule": "foreach", "list": "configuration.Rounds.upfrom(1)", "element": "round", "rules": [
      { "rule": "assign", "to": "coin", "value": "sides" },
      { "rule": "shuffle", "list": "coin" },
      { "rule": "discard", "from": "coin", "count": 1 },
      { "rule": "parallelfor", "list": "players", "element": "player", "rules": [
        { "rule": "input-choice", "to": "player", "prompt": "Heads or tails?", "choices": "sides",
          "result": "player.call", "timeout": 10 }
      ]},
      { "rule": "global-message", "value": "Round {round}: {coin}" },
      { "rule": "foreach", "list": "players.collect(p, coin.contains(p.call))", "element": "winner", "rules": [
        { "rule": "add", "to": "winner.points", "value": 1 }
      ]}
    ]},
    { "rule": "scores", "score": "points", "ascending": false }
  ]
}
```

**Settings.** A value in `setup`, such as `3`, is a setting with that default. For more control, use
an object with `kind` and `prompt`. The kinds are `integer` (with an optional `range`), `string`,
`boolean`, `enum` (with `choices`), and three that the owner uploads as a JSON file:
`question-answer`, `multiple-choice` and `json`. The first four can have a `default`.

**Rules.**

| Kind | Rules |
| --- | --- |
| Control | `foreach`, `loop` (`while` or `until`), `inparallel`, `parallelfor`, `switch`, `when` |
| Lists | `extend`, `reverse`, `shuffle`, `sort`, `deal`, `discard` |
| Variables | `add`, and `assign`, which replaces a value |
| Time | `timer`, with the mode `exact`, `at most` or `track` |
| Input | `input-choice`, `input-text`, `input-vote` (can be `anonymous`), and `input-range`, which asks for a number |
| Output | `message`, `global-message`, `scores` |

`assign`, `input-range`, `anonymous`, and the setting kinds `integer`, `string`, `boolean`, `enum`
and `json` are additions to the format of the project description.

**Expressions.** Fields such as `list`, `value` in `assign`, and `condition` are expressions. They
have `+ - * / %`, comparisons, `&& || !`, text in single quotes, and these for lists: `.size`,
`.contains(x)`, `.collect(name, condition)`, and `.upfrom(n)`, which counts from `n` up to a number.
Asking a list for a field gives that field of every element, so `players.name` is everyone's name.
Messages and prompts are text, with expressions in `{braces}`.

**People.** `players` and `audience` always exist, and everyone has a `name`. A rule that changes a
player changes them everywhere, also when they are in another list. When someone doesn't answer in
time, the result is empty text.

`HighCard.game` and `GuessTheNumber.game` show the same rules in the `.game` language.

## How it works

```
webchat.html ─┐                 ┌─ GameSession ── GameEngine ── RuleExecuter ── GameState
text clients ─┴─ Server ─ Lobby ┤                                   │
                                └─ GameSession …              ExpressionEval
.game ── TreeInterpreter ───┐
.json ── JsonSpecification ─┴─ GameSpecification ── checkSpecification ── GameCatalog
```

- Both game formats become the same `GameSpecification`, so the engine doesn't know which was used.
- The server has one thread. Each game runs as C++20 coroutines that pause while they wait for an
  answer or a timer, so one slow player or endless rule doesn't stop the other games.
- The engine doesn't know about connections. It returns messages, questions and scores, which
  `Protocol` turns into text or JSON.

`lib/core` has the engine, the sessions and the commands. `lib/adapters` has networking and the
readers for game files. `tools` has the server and the clients. Web clients send and receive JSON
objects with a `type`; the full list is in `lib/core/src/WebCommands.cpp` and
`lib/core/src/Protocol.cpp`.

## Limits

- A value in a game can hold about 2 million items and characters, and lists inside each other can be
  250 levels deep. A game that goes past that ends with an error, and the other games go on.
- Sessions are kept in memory, so they end when the server stops.
- Phones must be able to reach the computer that runs the server. There are no accounts and no
  encryption, so run it on a network you trust.

## Team

Eight people made the course project in fall 2025. This is what the commit history shows each of
them worked on:

| Name | Main work |
| --- | --- |
| Ash Aung (hwa) | The first session registry and game state, and their connection to sessions. Reading a game's `configuration` and settings from `.game` files, and asking the owner for those settings when a session is created. Parsing of message and input rules. |
| Brandon Chattha (bnc) | Control structures: loops, `match` and the parallel rules. The first server administrator, multicast to groups in a session, and public and private sessions. |
| Drishty Dhiman (dda) | The first code that ran rounds of a game, and later the game state built from a specification, with its tests. Requests for player input: choice, range, text and vote. |
| Eshean Arumainathan (aea) | The first specification structure, the tree-sitter interpreter for `.game` files, expressions and how they are evaluated, the assignment rule, and connecting the state to the engine. |
| Fiona Cun (fca) | List operations and their rules, the first value type and its later rework, the timer, the first broadcaster, and tests for these. |
| Mahdi Beigahmadi | The first working game engine class, and fixes and tests for list operations. |
| Tasha Gandevia (tga) | The first game session class, then the lobby, users, commands and the manager for creating, joining, leaving and restarting sessions. The scores rule, the chat, and tests for these. |
| Yang Long (yla) | Bringing in the networking sample, the first lobby and session manager, the web page and its phone layout, the engine that ran games in the course version, and the final work on running rules. |

Most parts were changed by several people, so this names the main work and not every commit. The Git
history keeps every commit under its author's name.

After the course, in December 2026, the rules engine, the JSON format and the web page were rebuilt
on top of the team's lobby, sessions, game language and list operations.

The networking code and the grammar of the `.game` language are by Nick Sumner, who
also provided the project's starting code. It is under the MIT License, see
[LICENSE](LICENSE).
