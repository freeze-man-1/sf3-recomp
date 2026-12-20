#!/usr/bin/env python3
"""progress.py: write docs/progress.html, naming and native-code progress per system.

Usage: python3 tools/progress.py

Reads the retail functions (analysis/retail.pe and generated/retail, as funclist.py does) and:
  labels/retail_systems.tsv  address ranges of each system (game, engine, SDK libraries ...)
  labels/retail_labels.tsv   function names (confirmed / probable)
  labels/retail_native.tsv   functions rewritten as native code (status native or wip)
The page holds only counts and our own names, no game data, so it can be committed.
"""
import bisect
import csv
import datetime
import html
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
from funclist import Image, functions  # noqa: E402


def tsv(name):
    with open(os.path.join(ROOT, "labels", name), newline="") as f:
        return list(csv.DictReader(f, delimiter="\t"))


def pct(n, d):
    return 100.0 * n / d if d else 0.0


def bar(parts, total):
    """A stacked bar: parts is [(count, css class, title)]."""
    segs = "".join(
        f'<span class="{c}" style="width:{pct(n, total):.3f}%" title="{html.escape(t)}"></span>'
        for n, c, t in parts if n)
    return f'<div class="bar">{segs}</div>'


def main():
    img = Image(os.path.join(ROOT, "analysis", "retail.pe"))
    funcs = functions(img, os.path.join(ROOT, "generated", "retail", "codegen.partition.json"))
    systems = tsv("retail_systems.tsv")
    labels = {int(r["address"], 16): r for r in tsv("retail_labels.tsv")}
    native = {int(r["address"], 16): r for r in tsv("retail_native.tsv")}
    # Import stubs are not in codegen's function list; each is 16 bytes in the binary.
    for a, r in labels.items():
        if r["source"] == "codegen":
            funcs.setdefault(a, 16)

    starts = [int(s["start"], 16) for s in systems]
    stats = [dict(s, n=0, bytes=0, conf=0, prob=0, conf_b=0, prob_b=0, nat=0, wip=0, nat_b=0,
                  wip_b=0, names=[]) for s in systems]
    other = dict(system="Unassigned", kind="other", note="Outside every range in retail_systems.tsv",
                 start="", end="", n=0, bytes=0, conf=0, prob=0, conf_b=0, prob_b=0, nat=0, wip=0,
                 nat_b=0, wip_b=0, names=[])
    for a, size in funcs.items():
        i = bisect.bisect_right(starts, a) - 1
        st = stats[i] if i >= 0 and a < int(systems[i]["end"], 16) else other
        st["n"] += 1
        st["bytes"] += size
        lab = labels.get(a)
        if lab and lab["status"] == "confirmed":
            st["conf"] += 1
            st["conf_b"] += size
        elif lab and lab["status"] == "probable":
            st["prob"] += 1
            st["prob_b"] += size
        if lab:
            st["names"].append((a, lab["name"], lab["status"]))
        nat = native.get(a)
        if nat and nat["status"] == "native":
            st["nat"] += 1
            st["nat_b"] += size
        elif nat and nat["status"] == "wip":
            st["wip"] += 1
            st["wip_b"] += size
    if other["n"]:
        stats.append(other)

    tot = {k: sum(s[k] for s in stats) for k in
           ("n", "bytes", "conf", "prob", "nat", "wip", "conf_b", "prob_b", "nat_b", "wip_b")}

    game = {k: sum(s[k] for s in stats if s["kind"] == "game") for k in tot}

    def summary_card(title, done, part, total, unit, words=("done", "in progress")):
        return (f'<div class="card"><div class="label">{title}</div>'
                f'<div class="big">{pct(done + part, total):.1f}%</div>'
                f'<div class="sub">{done:,} {words[0]} · {part:,} {words[1]} · {total:,} {unit}</div></div>')

    def kb(b):
        return f"{b / 1024:,.1f} KB" if b < 100 * 1024 else f"{b // 1024:,} KB"

    def size_card(title, done, part, total):
        sub = f"{kb(done)} native"
        if part:
            sub += f" · {kb(part)} in progress"
        sub += f" · {kb(total)} of code"
        return (f'<div class="card"><div class="label">{title}</div>'
                f'<div class="big">{pct(done + part, total):.1f}%</div>'
                f'<div class="sub">{sub}</div></div>')

    rows = []
    for s in stats:
        n, b = s["n"], s["bytes"]
        unnamed = n - s["conf"] - s["prob"]
        names = "".join(
            f'<li><code>{a:08X}</code> {html.escape(nm)}'
            f'{"" if st == "confirmed" else " <em>probable</em>"}</li>'
            for a, nm, st in sorted(s["names"]))
        details = (f'<details><summary>{len(s["names"])} named functions</summary>'
                   f'<ul class="names">{names}</ul></details>') if s["names"] else ""
        rng = f'{s["start"]}–{s["end"]}' if s["start"] else ""
        rows.append(f"""
<section class="sys kind-{s['kind']}">
  <div class="head">
    <h2>{html.escape(s['system'])}</h2>
    <span class="tag">{s['kind']}</span>
    <span class="range">{rng}</span>
  </div>
  <p class="note">{html.escape(s['note'])}</p>
  <div class="row"><span class="what">Named</span>{bar([(s['conf'], 'conf', 'confirmed'), (s['prob'], 'prob', 'probable')], n)}
    <span class="num">{s['conf']:,} confirmed · {s['prob']:,} probable · {unnamed:,} unnamed of {n:,}</span></div>
  <div class="row"><span class="what">Native</span>{bar([(s['nat_b'], 'nat', 'native'), (s['wip_b'], 'wip', 'in progress')], b)}
    <span class="num">{s['nat']:,} native · {s['wip']:,} in progress of {n:,} · {pct(s['nat_b'], b):.1f}% of {b / 1024:,.0f} KB</span></div>
  {details}
</section>""")

    when = datetime.date.today().isoformat()
    page = f"""<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Spectral Force 3 retail: function progress</title>
<style>
:root {{ --bg:#14161c; --panel:#1d2029; --line:#2c303c; --text:#e6e6ea; --dim:#9aa0ad;
  --conf:#4caf7a; --prob:#a3d9b8; --nat:#e0b04a; --wip:#f3dc9e; --empty:#2a2e39; }}
* {{ box-sizing:border-box; }}
body {{ margin:0; background:var(--bg); color:var(--text);
  font:15px/1.5 system-ui, -apple-system, "Segoe UI", sans-serif; }}
main {{ max-width:1000px; margin:0 auto; padding:32px 20px 60px; }}
h1 {{ font-size:26px; margin:0 0 4px; }}
.lede {{ color:var(--dim); margin:0 0 24px; }}
.cards {{ display:grid; grid-template-columns:repeat(auto-fit,minmax(220px,1fr)); gap:12px; margin-bottom:28px; }}
.card {{ background:var(--panel); border:1px solid var(--line); border-radius:10px; padding:14px 16px; }}
.card .label {{ color:var(--dim); font-size:13px; }}
.card .big {{ font-size:30px; font-weight:650; font-variant-numeric:tabular-nums; }}
.card .sub {{ color:var(--dim); font-size:13px; }}
.legend {{ display:flex; gap:18px; flex-wrap:wrap; color:var(--dim); font-size:13px; margin-bottom:16px; }}
.legend i {{ display:inline-block; width:12px; height:12px; border-radius:3px; margin-right:6px; vertical-align:-1px; }}
.sys {{ background:var(--panel); border:1px solid var(--line); border-radius:10px; padding:14px 16px; margin-bottom:12px; }}
.head {{ display:flex; align-items:baseline; gap:10px; flex-wrap:wrap; }}
.head h2 {{ font-size:17px; margin:0; }}
.tag {{ font-size:11px; text-transform:uppercase; letter-spacing:.05em; color:var(--dim);
  border:1px solid var(--line); border-radius:4px; padding:0 6px; }}
.kind-game .tag {{ color:var(--nat); border-color:var(--nat); }}
.kind-engine .tag {{ color:var(--prob); border-color:var(--prob); }}
.range {{ margin-left:auto; color:var(--dim); font:12px ui-monospace, monospace; }}
.note {{ color:var(--dim); font-size:13px; margin:4px 0 10px; }}
.row {{ display:grid; grid-template-columns:56px 1fr; gap:4px 10px; align-items:center; margin:6px 0; }}
.what {{ color:var(--dim); font-size:13px; }}
.num {{ grid-column:2; color:var(--dim); font-size:12px; font-variant-numeric:tabular-nums; }}
.bar {{ height:12px; background:var(--empty); border-radius:6px; overflow:hidden; display:flex; }}
.bar span {{ height:100%; display:block; }}
.conf {{ background:var(--conf); }} .prob {{ background:var(--prob); }}
.nat {{ background:var(--nat); }} .wip {{ background:var(--wip); }}
details {{ margin-top:8px; }}
summary {{ cursor:pointer; color:var(--dim); font-size:13px; }}
.names {{ columns:2 300px; font-size:13px; margin:8px 0 0; padding-left:18px; }}
.names code {{ color:var(--dim); font-size:12px; }}
.names em {{ color:var(--prob); font-style:normal; font-size:11px; }}
footer {{ color:var(--dim); font-size:12px; margin-top:24px; }}
</style></head>
<body><main>
<h1>Spectral Force 3 retail: function progress</h1>
<p class="lede">Retail build (June 2008), {tot['n']:,} functions in {len(stats)} systems. Updated {when}.</p>
<div class="cards">
  {summary_card("Functions named", tot['conf'], tot['prob'], tot['n'], "functions", ("confirmed", "probable"))}
  {summary_card("Game code named", game['conf'], game['prob'], game['n'], "game functions", ("confirmed", "probable"))}
  {summary_card("Native functions", tot['nat'], tot['wip'], tot['n'], "functions", ("native", "in progress"))}
  {size_card("Native code (by size)", tot['nat_b'], tot['wip_b'], tot['bytes'])}
  {size_card("Native game code (by size)", game['nat_b'], game['wip_b'], game['bytes'])}
</div>
<div class="legend"><span><i class="conf"></i>confirmed name</span><span><i class="prob"></i>probable name</span>
<span><i class="nat"></i>native code</span><span><i class="wip"></i>native, in progress</span></div>
{''.join(rows)}
<footer>Native: a function rewritten as readable C++ that replaces the recompiled one, listed in
labels/retail_native.tsv; the bar is measured in code size. System ranges are approximate
(labels/retail_systems.tsv). Regenerate with <code>python3 tools/progress.py</code>.</footer>
</main></body></html>
"""
    out = os.path.join(ROOT, "docs", "progress.html")
    with open(out, "w") as f:
        f.write(page)
    print(f"wrote {out}: {tot['n']} functions, {tot['conf']} confirmed, {tot['prob']} probable, "
          f"{tot['nat']} native; unassigned {other['n']}")


if __name__ == "__main__":
    sys.exit(main())
