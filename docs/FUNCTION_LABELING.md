# Labelling the retail build's functions

Instructions for whoever (person or AI) names functions in the **retail** build of
Spectral Force 3 (`sf3_retail`, XEX 2008-06-22). Your results are imported with
`tools/import_labels.py`, which checks every row.

## The one rule

**Mark a name `confirmed` only when you know for certain that it is the function's name**:
the binary says so (a string that names the function, an XDK API with a known message id or
import, an assert that quotes the function), or it is a standard library routine whose code
you recognised in full (`memcpy`, `strlen`, `sprintf`...). Everything else is `probable` at
most: a name you made up from what the function does is `probable`, however sure you are of
what it does. If you are not sure, leave the function out. A wrong `confirmed` is much worse
than a missing one.

## What you get

| File | What it is |
|---|---|
| `analysis/retail_functions.tsv` | Every function (14,607), one row each, with the evidence below. Made by `python3 tools/funclist.py`. Contains strings from the game: do not publish it. |
| `labels/retail_labels.tsv` | The names known so far. Do not edit it; send your own file instead. |
| `tools/funcdump.py <addr> [--devkit]` | Disassembly of a function with its strings, calls and known names written next to the instructions. `--devkit` also shows the matching function of the devkit build, which sometimes has more strings. |

Columns of `retail_functions.tsv`:

| Column | Meaning |
|---|---|
| `address` | Start address (hex, no `0x`). This is the function's identity. |
| `size` | Bytes. |
| `section` | `.text` is the game and most libraries; `.embsec_*` are XDK library sections. |
| `name`, `status` | The current label, if any (`confirmed`, `probable`, or `unknown`). |
| `callers` | How many direct calls reach it. |
| `calls_named` | Names of labelled functions it calls. Imports (`XamInputGetState`, `NtCreateFile`, `sprintf`...) are already labelled, so this column tells you a lot. |
| `devkit_address`, `devkit_similarity` | The same function in the April 2008 devkit build, and how alike the code is (1.0 = identical apart from addresses). |
| `source_file` | A source file named in its asserts, for example `.\Stage\Battle\States\BSLevelUp.cpp` or an XDK path like `e:\xenon\mar08\...\xgraphics\...`. Tells you which file, not which function. |
| `vtables` | `TABLE[slot]` for each virtual function table that holds it. Functions in one table are methods of one class. |
| `strings` | Text it references, joined with ` | `. |
| `devkit_only_strings` | Text only the devkit version references (debug messages removed from retail). |

The game was built without C++ type information, so there are no class names in the
binary; do not invent class names and mark them confirmed.

## What to send back

One tab-separated text file with this header row and one row per function you labelled:

```
address	name	status	evidence	source
82207060	Sf3Music::GetStatus	probable	calls XMPGetStatus (824F6478 stub) and maps its state to 0/1/2	ai-name
825615A4	XMsgInProcessCall	confirmed	XDK: called by every XMP wrapper as (0xFA, message id, buffer, 0)	ai-name
```

- `address`: hex, 8 digits, with or without `0x`; must be a function start from the list.
- `name`: a C or C++ name: `Foo`, `Foo_Bar`, `CBattle::Update`, `CBattle::~CBattle`.
  No spaces, no arguments.
- `status`: `confirmed` or `probable` (see the rule above). `unknown` rows are ignored.
- `evidence`: one line saying why: the string, the import, the message id, the assert. Required
  for `confirmed`. Write the evidence, not "obvious".
- `source`: your name or the tool's, so we know where a label came from.

One function per row, no duplicates. Leave out functions you have nothing to say about.

## Where the certain names are

Work in this order; it finds confirmed names fastest:

1. **Standard library routines** (`memcpy`, `memset`, `strcmp`, `strlen`, `sprintf`
   wrappers, `operator new`...): small, many `callers`, recognisable code.
2. **XDK library functions**: thin wrappers around imports or XAM messages
   (`calls_named` shows the import). The XDK documents their names, and the import or message
   id proves which one it is.
3. **Functions whose strings name them**: log or assert text such as
   `"CBattleStage::Init failed"`.
4. **Everything else** as `probable`, with what it does: file loaders by their paths
   (`MISC\PARAM.XML`), state classes by their source file and vtable.

## Importing (for the project)

```sh
python3 tools/import_labels.py their_labels.tsv --dry-run   # check first
python3 tools/import_labels.py their_labels.tsv
python3 tools/funclist.py                                   # refresh the evidence list
```

The importer stops if any row is invalid, never changes a name this project confirmed itself
(source `sf3` or `codegen`), and reports two different confirmed names for one function as a
conflict instead of picking one.
