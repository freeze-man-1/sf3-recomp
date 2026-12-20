#!/usr/bin/env python3
"""import_labels.py: check a labelling file and merge it into labels/retail_labels.tsv.

Usage: python3 tools/import_labels.py <their_labels.tsv> [--source NAME] [--dry-run]

The file is the format in docs/FUNCTION_LABELING.md: tab separated, a header row, columns
address, name, status, evidence (and optionally source). Rows are checked first; nothing is
written if any row is invalid. Merge rules:
  - A name already confirmed by this project (source sf3 or codegen) is never changed.
  - confirmed replaces probable or nothing; probable replaces nothing.
  - Two different confirmed names for one function is a conflict: reported, not merged.
  - status unknown rows are ignored.
"""
import argparse
import csv
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LABELS = os.path.join(ROOT, "labels", "retail_labels.tsv")
FIELDS = ["address", "name", "status", "evidence", "source"]
RANK = {"unknown": 0, "probable": 1, "confirmed": 2}
# A C or C++ name: Foo, Foo_Bar, CFoo::Bar, ns::CFoo::~CFoo, CFoo::operator=, CFoo::`vftable'
NAME = re.compile(r"^(?:[A-Za-z_]\w*::)*(?:~?[A-Za-z_]\w*|operator\S+)$")
OURS = {"sf3", "codegen"}


def read(path):
    with open(path, newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("file")
    ap.add_argument("--source", default=None, help="who made the labels, if the file has no source column")
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    starts = {int(a, 16) for a in json.load(open(os.path.join(
        ROOT, "generated", "retail", "codegen.partition.json")))["assignments"]}
    current = {int(r["address"], 16): r for r in read(LABELS)} if os.path.exists(LABELS) else {}

    errors, rows = [], []
    for n, r in enumerate(read(args.file), start=2):
        r = {k: (r.get(k) or "").strip() for k in FIELDS}
        r["source"] = r["source"] or args.source or "import"
        try:
            a = int(r["address"].removeprefix("0x").removeprefix("0X"), 16)
        except ValueError:
            errors.append(f"line {n}: bad address {r['address']!r}")
            continue
        if a not in starts:
            errors.append(f"line {n}: {a:08X} is not the start of a retail function")
        if r["status"] not in RANK:
            errors.append(f"line {n}: status must be confirmed, probable or unknown, not {r['status']!r}")
        if r["status"] != "unknown" and not NAME.match(r["name"]):
            errors.append(f"line {n}: {r['name']!r} is not a C/C++ function name")
        if r["status"] == "confirmed" and len(r["evidence"]) < 10:
            errors.append(f"line {n}: a confirmed name needs its evidence")
        rows.append((a, r))
    seen = {}
    for a, r in rows:
        if a in seen and seen[a]["name"] != r["name"]:
            errors.append(f"{a:08X} is labelled twice in the file ({seen[a]['name']}, {r['name']})")
        seen[a] = r
    if errors:
        print("\n".join(errors[:50]))
        print(f"{len(errors)} problem(s); nothing imported.")
        return 1

    added = upgraded = kept = 0
    conflicts = []
    for a, r in rows:
        if r["status"] == "unknown":
            continue
        old = current.get(a)
        if old is None:
            current[a] = r
            added += 1
        elif old["name"] == r["name"]:
            if RANK[r["status"]] > RANK[old["status"]] and old["source"] not in OURS:
                current[a] = r
                upgraded += 1
            else:
                kept += 1
        elif old["source"] in OURS or (old["status"] == "confirmed" and r["status"] == "confirmed"):
            conflicts.append(f"{a:08X}: have {old['name']} ({old['status']}, {old['source']}), "
                             f"file says {r['name']} ({r['status']})")
        elif RANK[r["status"]] > RANK[old["status"]]:
            current[a] = r
            upgraded += 1
        else:
            kept += 1

    for c in conflicts:
        print("conflict", c)
    print(f"{added} added, {upgraded} upgraded, {kept} unchanged, {len(conflicts)} conflict(s)")
    if args.dry_run:
        print("dry run: nothing written")
        return 0
    os.makedirs(os.path.dirname(LABELS), exist_ok=True)
    with open(LABELS, "w", newline="") as f:
        w = csv.DictWriter(f, FIELDS, delimiter="\t", lineterminator="\n")
        w.writeheader()
        for a in sorted(current):
            w.writerow({"address": f"{a:08X}", **{k: current[a].get(k, "") for k in FIELDS[1:]}})
    return 0


if __name__ == "__main__":
    sys.exit(main())
