#!/usr/bin/env python3
"""Merge WiiCompiled shader caches into one base pack.

    python -I tools/merge_shaders.py <file.db or folder> [...] [-o OUTPUT]

Give it the current base pack (initial_pipeline_cache.db) and the
pipeline_cache.db files collected from the players, taken with the game closed.
A folder means every .db file inside it, subfolders included.

The result goes to out/shaders/initial_pipeline_cache.db. Put it next to the
WiiCompiled program in place of the base pack: at the next start the game adds
its entries to the player's own cache. The input files are never modified.
"""

import argparse
import os
import shutil
import sqlite3
import sys
import tempfile
from pathlib import Path

DEFAULT_OUTPUT = Path(__file__).resolve().parent.parent / "out" / "shaders" / "initial_pipeline_cache.db"

COLUMNS = "type, hash, config_version, config_size, config, first_frame_used"

# Same pipeline twice: the newest recipe format wins, then the one the game
# needed earliest, so that it gets compiled first.
UPSERT = f"""
INSERT INTO pipeline_cache ({COLUMNS}) VALUES (?, ?, ?, ?, ?, ?)
ON CONFLICT(type, hash) DO UPDATE SET
    config_size = CASE WHEN excluded.config_version > config_version THEN excluded.config_size ELSE config_size END,
    config = CASE WHEN excluded.config_version > config_version THEN excluded.config ELSE config END,
    config_version = MAX(config_version, excluded.config_version),
    first_frame_used = MIN(first_frame_used, excluded.first_frame_used)
"""


def find_inputs(paths):
    for path in map(Path, paths):
        if path.is_dir():
            yield from sorted(path.rglob("*.db"))
        else:
            yield path


def is_valid(row):
    kind, key, version, size, config, frame = row
    return (all(isinstance(value, int) for value in (kind, key, version, size, frame))
            and isinstance(config, bytes) and len(config) == size
            and kind >= 0 and version >= 0 and 0 <= frame <= 0xFFFFFFFF)


def read_cache(path, work):
    """Return (schema, rows, private copy) of a cache file."""
    if not path.is_file():
        raise OSError("file not found")
    folder = Path(tempfile.mkdtemp(dir=work))
    copy = folder / "cache.db"
    shutil.copyfile(path, copy)
    # Entries not yet written into the main file, if the game did not close cleanly.
    wal = path.with_name(path.name + "-wal")
    if wal.is_file():
        shutil.copyfile(wal, folder / "cache.db-wal")

    db = sqlite3.connect(copy)
    try:
        schema = db.execute("SELECT value FROM aurora_schema").fetchone()
        if schema is None:
            raise sqlite3.DatabaseError("no schema version")
        rows = db.execute(f"SELECT {COLUMNS} FROM pipeline_cache").fetchall()
    finally:
        db.close()
    return schema[0], rows, copy


def main():
    parser = argparse.ArgumentParser(description="Merge WiiCompiled shader caches into one base pack.")
    parser.add_argument("inputs", nargs="+", help="cache files, or folders containing them")
    parser.add_argument("-o", "--output", type=Path, default=DEFAULT_OUTPUT, help="default: %(default)s")
    args = parser.parse_args()

    with tempfile.TemporaryDirectory() as work:
        caches = []
        for path in find_inputs(args.inputs):
            try:
                caches.append((path, *read_cache(path, work)))
            except (OSError, sqlite3.Error) as error:
                print(f"skipped {path}: {error}")
        if not caches:
            sys.exit("No readable shader cache among the inputs.")

        # The newest layout among the inputs is the one kept.
        schema = max(cache[1] for cache in caches)
        usable = [cache for cache in caches if cache[1] == schema]
        for path, other, _, _ in caches:
            if other != schema:
                print(f"skipped {path}: old schema {other}, the others use {schema}")

        merged = Path(work) / "merged.db"
        source = sqlite3.connect(usable[0][3])
        db = sqlite3.connect(merged)
        try:
            # Start from a full copy of one input, to keep its tables and index.
            source.backup(db)
            db.execute("PRAGMA journal_mode=DELETE")
            db.execute("DELETE FROM pipeline_cache")
            total = 0
            for path, _, rows, _ in usable:
                good = [row for row in rows if is_valid(row)]
                db.executemany(UPSERT, good)
                count = db.execute("SELECT COUNT(*) FROM pipeline_cache").fetchone()[0]
                bad = f", {len(rows) - len(good)} damaged" if len(rows) != len(good) else ""
                print(f"{path}: {len(good)} entries, {count - total} new{bad}")
                total = count
            db.commit()
        finally:
            source.close()
            db.close()

        args.output.parent.mkdir(parents=True, exist_ok=True)
        staged = args.output.with_name(args.output.name + ".tmp")
        shutil.copyfile(merged, staged)
        os.replace(staged, args.output)

    print(f"\n{total} entries written to {args.output}")


if __name__ == "__main__":
    main()
