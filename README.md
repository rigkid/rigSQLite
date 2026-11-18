# rigSQLite

SQLite file I/O for **RigKit**. Vendors the official amalgamation and exposes a thin RAII helper. There is no ORM and no schedule/calendar POD in this pack.

```cpp
#include "SqliteDb.h"

rig::sqlite::Db db;
db.open(AppPaths::joinPath(AppPaths::getDataDir(), "sqlite/demo.sqlite"));
db.exec("CREATE TABLE IF NOT EXISTS notes ("
		"id INTEGER PRIMARY KEY, title TEXT NOT NULL, body TEXT NOT NULL, updated INTEGER NOT NULL)");
db.exec("INSERT INTO notes(title, body, updated) VALUES (?, ?, ?)",
		{rig::sqlite::Value::t("hello"), rig::sqlite::Value::t("body"), rig::sqlite::Value::i(0)});
```

Compile flags: `SQLITE_THREADSAFE=0` (SUDE is one thread), `SQLITE_OMIT_LOAD_EXTENSION`, `SQLITE_DQS=0`.

Amalgamation: 3.53.4 under `third_party/sqlite/` ([blessing](https://sqlite.org/copyright.html)).

## Example

A notes app: list, search, edit, delete. Notes stay in `<exeDir>/data/sqlite/demo.sqlite`.

```bash
cmake -S packs/rigSQLite/examples/sqlite -B packs/rigSQLite/examples/sqlite/build
cmake --build packs/rigSQLite/examples/sqlite/build --target sqlite
# packs/rigSQLite/examples/sqlite/build/bin/sqlite --smoke-sqlite
```

`--smoke-sqlite` opens a db, inserts / updates / deletes one row, and exits.

Content-scheduler calendar (ECS POD + month view) lives in the host as `examples/calendar`.

## Style

Format first-party `src/` and `examples/` with clang-format before commit (never `third_party/`).

```bash
./tools/format.sh
./tools/install-hooks.sh    # once per clone - pre-commit formats staged C/C++
```

Hooks only look for `clang-format` on PATH and warn, without formatting, when it is missing. Put it on PATH:

- **Windows:** install [LLVM](https://github.com/llvm/llvm-project/releases) (enable "Add LLVM to the system PATH"), or `winget install LLVM.LLVM`, then open a new shell. Confirm: `clang-format --version`.
- **macOS:** `brew install clang-format`
- **Linux:** `sudo apt install clang-format`

From a RigKit host checkout, `tools\install-hooks.bat` / `./tools/install-hooks.sh` wires every pack repo. Full policy: [RigKit packs Style](https://github.com/rigkid/RigKit/blob/main/packs/README.md#style).

[API/docs](https://rigkid.github.io/rigSQLite/)
