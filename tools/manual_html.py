#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/MANUAL.md -> docs/manual.html. The Markdown is the source; run this after editing it.

  tools/manual_html.py [IN.md [OUT.html]] [--fragment]

docs/MANUAL-ja.md -> docs/manual-ja.html is the Japanese translation, made the same way (the language is in the
file's name). Its headings say the English manual's ids, so a link works in both: ### リスト {#lists}

--fragment writes the page without its <!doctype>/<html>/<head>/<body> wrapper (for hosts that
add their own); the default is a complete document that opens in any browser.

Handles what the manual uses: headings, paragraphs, **bold**, `code`, lists, tables, fenced
code, rules, and the contents list (linked to the sections by number). An image is
![what it shows](src "caption"): the alt text says what the picture shows (a screen: its text), the
caption what it is for; without a caption, the alt text is both."""
import base64
import html
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1]
PART_COLOURS = {"909": "#e8860f", "808": "#e0483e", "303A": "#4fae3a", "303B": "#2e9bd6", "BREAK": "#a066e0"}

CSS = """
:root {
  --ground: #f4f5f6; --sheet: #ffffff; --ink: #1c1f23; --muted: #5b626a; --rule: #d9dde1;
  --accent: #a35a08; --code-bg: #eef0f2; --swatch-ring: rgba(0,0,0,.18);
  color-scheme: light;
}
@media (prefers-color-scheme: dark) {
  :root:not([data-theme="light"]) {
    --ground: #131518; --sheet: #1a1d21; --ink: #e6e8eb; --muted: #9aa1a9; --rule: #2d3137;
    --accent: #f0a043; --code-bg: #24282d; --swatch-ring: rgba(255,255,255,.22);
    color-scheme: dark;
  }
}
:root[data-theme="dark"] {
  --ground: #131518; --sheet: #1a1d21; --ink: #e6e8eb; --muted: #9aa1a9; --rule: #2d3137;
  --accent: #f0a043; --code-bg: #24282d; --swatch-ring: rgba(255,255,255,.22);
  color-scheme: dark;
}
body {
  background: var(--ground); color: var(--ink); margin: 0;
  font: 400 17px/1.6 "Barlow", "Helvetica Neue", Arial, sans-serif;
  padding-inline: 16px; padding-block: 32px 64px;
}
main { max-width: 46rem; margin: 0 auto; }
h1, h2, h3 { font-family: "Barlow Semi Condensed", "Barlow", "Arial Narrow", sans-serif; text-wrap: balance; line-height: 1.15; }
h1 { font-size: 2.3rem; font-weight: 700; margin: 0 0 .3rem; letter-spacing: -.01em; }
h2 { font-size: 1.55rem; font-weight: 600; margin: 3rem 0 .8rem; padding-top: 1rem; border-top: 1px solid var(--rule); }
h2 .num { color: var(--accent); margin-right: .35em; font-variant-numeric: tabular-nums; }
h3 { font-size: 1.2rem; font-weight: 600; margin: 2rem 0 .5rem; }
p, li { max-width: 65ch; }
p { margin: 0 0 1rem; }
ul, ol { padding-left: 1.3rem; margin: 0 0 1rem; }
li { margin: .2rem 0; }
strong { font-weight: 600; }
a { color: var(--accent); text-underline-offset: 2px; }
a:focus-visible { outline: 2px solid var(--accent); outline-offset: 2px; border-radius: 2px; }
code, pre { font-family: "IBM Plex Mono", ui-monospace, Menlo, Consolas, monospace; font-size: .86em; }
code { background: var(--code-bg); padding: .08em .35em; border-radius: 4px; }
pre { background: var(--code-bg); padding: 14px 16px; border-radius: 8px; overflow-x: auto; line-height: 1.45; margin: 0 0 1.2rem; }
pre code { background: none; padding: 0; font-size: inherit; }
hr { display: none; }
.table { overflow-x: auto; margin: 0 0 1.3rem; }
table { border-collapse: collapse; width: 100%; font-size: .95rem; font-variant-numeric: tabular-nums; }
th, td { text-align: left; vertical-align: top; padding: .45rem .7rem .45rem 0; border-bottom: 1px solid var(--rule); }
th { font-family: "Barlow Semi Condensed", "Barlow", sans-serif; font-weight: 600; text-transform: uppercase; letter-spacing: .04em; font-size: .82rem; color: var(--muted); }
td:first-child { white-space: nowrap; }
.table.tasks td:first-child { white-space: normal; min-width: 9rem; width: 32%; }
.lede { color: var(--muted); margin-bottom: 1.6rem; }
.status { background: var(--sheet); border: 1px solid var(--rule); border-radius: 8px; padding: 12px 16px; }
.status p { margin: 0; }
a.home { color: inherit; text-decoration: none; }
main > a.home { display: inline-block; font: 700 1rem "Barlow Semi Condensed", "Barlow", sans-serif; letter-spacing: .03em; color: var(--muted); margin: 0 0 .4rem; }
a.home:hover { color: var(--accent); }
pre:focus-visible, .table:focus-visible { outline: 2px solid var(--accent); outline-offset: 2px; }
summary:focus-visible { outline: 2px solid var(--accent); outline-offset: 2px; border-radius: 2px; }
.skip { position: absolute; left: 16px; top: -100px; background: var(--sheet); color: var(--accent); padding: 8px 14px;
        border: 2px solid var(--accent); border-radius: 8px; font-weight: 600; z-index: 10; }
.skip:focus { top: 12px; }
.callout { border-left: 3px solid var(--accent); background: var(--sheet); border-radius: 0 8px 8px 0; padding: 10px 16px; margin: 0 0 1.2rem; max-width: 65ch; }
.callout p { margin: 0; }
details { border: 1px solid var(--rule); border-radius: 8px; padding: 0 16px; margin: 0 0 1.2rem; }
details > summary { cursor: pointer; padding: 10px 0; font-weight: 600; color: var(--muted); }
details[open] > summary { margin-bottom: .4rem; }
details > :last-child { margin-bottom: 1rem; }
.swatch { display: inline-block; width: .7em; height: .7em; border-radius: 3px; margin-right: .4em; vertical-align: .02em; box-shadow: 0 0 0 1px var(--swatch-ring); }
nav.contents ol { columns: 2 14rem; column-gap: 2rem; padding-left: 1.3rem; }
.figs { display: flex; flex-wrap: wrap; gap: 20px; margin: .4rem 0 1.6rem; }
figure { margin: 0; flex: 0 1 auto; }
figure img { display: block; max-width: 100%; height: auto; border-radius: 10px; }
figure.shot img { width: 300px; image-rendering: pixelated; box-shadow: 0 0 0 1px var(--rule); }
figure.wide { flex-basis: 100%; }
figure.wide img { width: 100%; }
figcaption { color: var(--muted); font-size: .88rem; margin-top: .4rem; max-width: 300px; }
figure.wide figcaption { max-width: none; }
nav.contents li { break-inside: avoid; }
@media (prefers-reduced-motion: no-preference) { html { scroll-behavior: smooth; } }
"""


# a table wider than the page scrolls: then the keyboard can reach it (and it has a name)
SCRIPT = """<script>
(() => {
  const tables = [...document.querySelectorAll(".table")];
  tables.forEach((t) => {
    const th = t.querySelector("th");
    t.setAttribute("aria-label", "@TABLE@" + (th ? ": " + th.textContent : ""));
  });
  const fit = () => tables.forEach((t) => {
    if (t.scrollWidth > t.clientWidth + 1) { t.tabIndex = 0; t.setAttribute("role", "region"); }
    else { t.removeAttribute("tabindex"); t.removeAttribute("role"); }
  });
  fit();
  addEventListener("resize", fit);
})();
</script>
"""


def inline(t):
    t = html.escape(t, quote=False)
    t = re.sub(r"`([^`]+)`", r"<code>\1</code>", t)
    t = re.sub(r"\*\*([^*]+)\*\*", r"<strong>\1</strong>", t)
    t = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", lambda m: f'<a href="{m.group(2)}">{m.group(1)}</a>', t)
    for name, col in PART_COLOURS.items():          # a part named at the start of a table cell gets its swatch
        t = re.sub(rf"^<strong>{name}</strong>", f'<span class="swatch" style="background:{col}"></span><strong>{name}</strong>', t)
    return t


# the words the page itself adds, by language
WORDS = {
    "en": {"contents": "Contents", "command": "Command", "commands": "Commands", "table": "Table", "skip": "Skip to content",
           "title": "Manual · X0X", "about": "The manual for X0X, groovebox firmware for the M-VAVE FM-1."},
    "ja": {"contents": "目次", "command": "コマンド", "commands": "コマンド", "table": "表", "skip": "本文へスキップ",
           "title": "マニュアル · X0X", "about": "X0X のマニュアル。M-VAVE FM-1 用グルーヴボックスファームウェアです。"},
}
W = WORDS["en"]
CSS_JA = """body { font-family: "Barlow", "Helvetica Neue", Arial, "Hiragino Kaku Gothic ProN", "Hiragino Sans", "Yu Gothic UI",
       "Noto Sans JP", "Meiryo", sans-serif; }
"""


def width(t):                                         # a kana or kanji is as wide as two letters
    return sum(2 if ord(c) > 0x2E80 else 1 for c in re.sub(r"\]\([^)]*\)", "]", t))


def heading(t):                                       # "リスト {#lists}" -> its text and its id
    m = re.match(r"(.*?)\s*\{#([a-z0-9-]+)\}$", t)
    return (m.group(1), m.group(2)) if m else (t, slug(t))


def slug(title):
    m = re.match(r"(\d+)\. ", title)                 # "8. Break", not "1.0.9 · 15 October" (an id each)
    return f"s{m.group(1)}" if m else re.sub(r"[^a-z0-9]+", "-", title.lower()).strip("-")


IMG_BASE = SRC / "docs"
EMBED = False                                         # --fragment: images as data URIs


def figure(alt, src, caption=None):
    path = IMG_BASE / src
    if EMBED:
        mime = "image/svg+xml" if src.endswith(".svg") else "image/png"
        url = f"data:{mime};base64," + base64.b64encode(path.read_bytes()).decode()
    else:
        url = src
    cls = "wide" if src.endswith(".svg") else "shot"
    return (f'<figure class="{cls}"><img src="{url}" alt="{html.escape(alt)}" loading="lazy">'
            f"<figcaption>{inline(caption or alt)}</figcaption></figure>")


def convert(md):
    lines = md.splitlines()
    out, i, contents, sections = [], 0, None, {}
    for ln in lines:                                  # section numbers -> ids, for the contents
        m = re.match(r"## (\d+)\. (.+)", ln)
        if m:
            sections[m.group(2).strip()] = f"s{m.group(1)}"
    while i < len(lines):
        ln = lines[i]
        if ln.startswith("```"):
            j = i + 1
            while j < len(lines) and not lines[j].startswith("```"):
                j += 1
            label = W["command"] if j - i == 2 else W["commands"]     # a pre scrolls: the keyboard can reach it
            out.append(f'<pre tabindex="0" aria-label="{label}"><code>' + html.escape("\n".join(lines[i + 1:j]), quote=False) +
                       "</code></pre>")
            i = j + 1
            continue
        if ln.startswith("!["):                      # consecutive image lines: one row of figures
            figs = []
            while i < len(lines) and (lines[i].startswith("![") or (not lines[i].strip() and i + 1 < len(lines)
                                                                    and lines[i + 1].startswith("!["))):
                m = re.match(r'!\[(.*)\]\((\S+)(?: "(.*)")?\)', lines[i])
                if m:
                    figs.append(figure(m.group(1), m.group(2), m.group(3)))
                i += 1
            out.append('<div class="figs">' + "".join(figs) + "</div>")
            continue
        if ln.strip().startswith("<details>"):          # a toggle: <details><summary>…</summary> … </details>
            m = re.match(r"\s*<details>\s*<summary>(.*)</summary>\s*$", ln)
            out.append(f"<details><summary>{inline(m.group(1)) if m else ''}</summary>")
            i += 1
            continue
        if ln.strip() == "</details>":
            out.append("</details>")
            i += 1
            continue
        if ln.startswith("> "):                           # a callout: the important bit
            para = []
            while i < len(lines) and lines[i].startswith(">"):
                para.append(lines[i][1:].strip())
                i += 1
            out.append(f'<div class="callout"><p>{inline(" ".join(para))}</p></div>')
            continue
        if ln.startswith("# "):                         # the title; X0X's own a way home (the site's root)
            t = ln[2:].strip()
            if t == "X0X":
                out.append('<h1><a class="home" href="../">X0X</a></h1>')
            else:
                out.append(f'<a class="home" href="../">X0X</a>\n<h1>{inline(t)}</h1>')
        elif ln.startswith("## "):
            t = ln[3:].strip()
            m = re.match(r"(\d+)\. (.+)", t)
            if t == W["contents"]:
                contents = True
                out.append(f'<nav class="contents" aria-label="{t}"><h2 id="contents">{t}</h2>')
            elif m:
                out.append(f'<h2 id="s{m.group(1)}"><span class="num">{m.group(1)}</span>{inline(m.group(2))}</h2>')
            else:
                out.append(f'<h2 id="{slug(t)}">{inline(t)}</h2>')
        elif ln.startswith("### "):
            t, at = heading(ln[4:].strip())
            out.append(f'<h3 id="{at}">{inline(t)}</h3>')
        elif ln.strip() == "---":
            if contents:
                out.append("</nav>")
                contents = None
            out.append("<hr>")
        elif ln.startswith("|"):
            rows = []
            while i < len(lines) and lines[i].startswith("|"):
                rows.append([c.strip() for c in lines[i].strip().strip("|").split("|")])
                i += 1
            head, body = rows[0], [r for r in rows[1:] if not set("".join(r)) <= set("-: ")]
            tasks = " tasks" if any(width(r[0]) > 24 for r in body) else ""    # sentences in the first column: they wrap
            out.append(f'<div class="table{tasks}"><table><thead><tr>' + "".join(f"<th>{inline(c)}</th>" for c in head) +
                       "</tr></thead><tbody>" + "".join("<tr>" + "".join(f"<td>{inline(c)}</td>" for c in r) + "</tr>"
                                                         for r in body) + "</tbody></table></div>")
            continue
        elif re.match(r"(\d+\.|-) ", ln):
            ordered = ln[0].isdigit()
            items = []
            while i < len(lines) and (re.match(r"(\d+\.|-) ", lines[i]) or (lines[i].startswith("  ") and items)):
                if lines[i].startswith("  "):
                    items[-1] += " " + lines[i].strip()
                else:
                    items.append(re.sub(r"^(\d+\.|-) ", "", lines[i]))
                i += 1
            if contents:
                items = [f'<a href="#{sections.get(t.strip(), slug(t))}">{inline(t)}</a>' for t in items]
            else:
                items = [inline(t) for t in items]
            tag = "ol" if ordered else "ul"
            out.append(f"<{tag}>" + "".join(f"<li>{t}</li>" for t in items) + f"</{tag}>")
            continue
        elif ln.strip():
            para = [ln]
            while i + 1 < len(lines) and lines[i + 1].strip() and not re.match(r"(#|\||```|---|\d+\. |- |!\[|> |\s*</?details)", lines[i + 1]):
                i += 1
                para.append(lines[i])
            text = inline(" ".join(p.strip() for p in para))
            if text.startswith("<strong>Status.</strong>"):
                out.append(f'<div class="status"><p>{text}</p></div>')
            elif out and out[-1].startswith("<h1>"):
                out.append(f'<p class="lede">{text}</p>')
            else:
                out.append(f"<p>{text}</p>")
        i += 1
    return "\n".join(out)


def main():
    args = [a for a in sys.argv[1:] if a != "--fragment"]
    global EMBED, W
    fragment = "--fragment" in sys.argv
    EMBED = fragment
    src = Path(args[0]) if args else SRC / "docs" / "MANUAL.md"
    dst = Path(args[1]) if len(args) > 1 else SRC / "docs" / src.with_suffix(".html").name.replace("MANUAL", "manual")
    md = src.read_text(encoding="utf-8")
    lang = "ja" if src.stem.endswith("-ja") else "en"
    W = WORDS[lang]
    h1 = re.search(r"^# (.+)$", md, re.M)
    title, what = (W["title"], W["about"]) if not h1 or h1.group(1) == "X0X" else (f"{h1.group(1)} · X0X", f"{h1.group(1)} for X0X, groovebox firmware for the M-VAVE FM-1.")
    body = convert(md)
    page = (f"<title>{html.escape(title)}</title>\n"
            f'<meta name="description" content="{html.escape(what)}">\n'
            '<link rel="preconnect" href="https://fonts.googleapis.com">\n'
            '<link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>\n'
            '<link rel="stylesheet" href="https://fonts.googleapis.com/css2?family=Barlow:wght@400;600&'
            'family=Barlow+Semi+Condensed:wght@600;700&family=IBM+Plex+Mono:wght@400&display=swap">\n'
            f"<style>{CSS}{CSS_JA if lang == 'ja' else ''}</style>\n<main>\n{body}\n</main>\n{SCRIPT.replace('@TABLE@', W['table'])}")
    skip = re.search(r'</nav>\n<hr>\n<h2 id="([^"]+)"', body)     # past the contents, or to the page
    page = page.replace("<main>", f'<a class="skip" href="#{skip.group(1) if skip else "content"}">{W["skip"]}</a>\n'
                        '<main id="content">', 1)
    if not fragment:
        head, _, rest = page.partition('<a class="skip"')
        rest = '<a class="skip"' + rest
        page = ('<!doctype html>\n<html lang="' + lang + '">\n<head>\n<meta charset="utf-8">\n'
                '<meta name="viewport" content="width=device-width, initial-scale=1">\n' + head +
                "</head>\n<body>\n" + rest + "</body>\n</html>\n")
    dst.write_text(page, encoding="utf-8")
    print(f"{dst}: {len(page)} bytes")


if __name__ == "__main__":
    main()
