# sqlite

![preview](img/preview.png)

A small notes app on **rigSQLite**. List, search, edit, and delete rows in
`<exeDir>/data/sqlite/demo.sqlite`.

```bash
cmake -S packs/rigSQLite/examples/sqlite -B packs/rigSQLite/examples/sqlite/build
cmake --build packs/rigSQLite/examples/sqlite/build --target sqlite
```

`--smoke-sqlite` inserts, updates, deletes one row, and exits 0.
