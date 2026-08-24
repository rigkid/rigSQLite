# SQLite amalgamation 3.53.4

Official amalgamation from https://sqlite.org/2026/sqlite-amalgamation-3530400.zip
(`sqlite3.c` + `sqlite3.h` only — not `shell.c`).

SQLite is public domain. See https://sqlite.org/copyright.html (blessing).

Compile flags are set in the pack CMakeLists (`SQLITE_THREADSAFE=0`,
`SQLITE_OMIT_LOAD_EXTENSION`, `SQLITE_DQS=0`).
