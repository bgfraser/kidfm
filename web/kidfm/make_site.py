#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# Copyright (C) 2026 bgfraser (kidfm). The package checks and the way the installer page is assembled follow
# SLOOP's web/make_site.py (Copyright (C) 2026 Leo Kuroshita, Hügelton Instruments; isod89).
"""Make kidfm's site (GitHub Pages, deployed by .github/workflows/site.yml):

  index.html                 the front page                  (web/kidfm/index.html)
  install/index.html         the installer: SLOOP's update logic (web/fm1pkg.js, web/fm1ota.js inlined) with
                             kidfm's package and its SHA-256   (web/kidfm/install.html)
  manual/index.html          KIDFM.md as a page
  disclaimer/index.html      DISCLAIMER.md as a page
  play/index.html            the firmware in the browser       (web/kidfm/play.html, web/kidfm/emu-worklet.js)
  play/kidfm-emu.wasm        the firmware for it, when there is one (tools/build_emu.py: build/emu/kidfm-emu.wasm)
  firmware/kidfm-VER.fwsc    the package
  img/                       assets/kidfm/*.png
  .nojekyll                  the files as they are

  python3 web/kidfm/make_site.py build/felucca.fwsc VER OUT_DIR [EMU_WASM]

Needs nothing but Python 3. OUT_DIR is replaced. EMU_WASM is the PLAY page's firmware; without the argument,
build/emu/kidfm-emu.wasm is taken if it is there, and if it is not the PLAY page says that it has no firmware.
"""
import hashlib
import html
import json
import re
import shutil
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
REPO = "https://github.com/bgfraser/kidfm"
BLOCKS, BLK, KEEP = 20, 0x30, 0x2F


def strip_module(src):
    """a module's source for inlining: no import, no export (as SLOOP's make_site.py)"""
    src = re.sub(r"^export\s+", "", src, flags=re.M)
    return re.sub(r"^import .*?;\n", "", src, flags=re.M)


def product_of(raw):
    """the package identity: one marker byte after each of the first 20 blocks (web/fm1pkg.js productOf)"""
    return "".join(chr((m - i - 1) & 0xFF) for i in range(BLOCKS) if (m := raw[i * BLK + KEEP]) != 0x7D)


def slug(text):
    return re.sub(r"[^a-z0-9]+", "-", re.sub(r"<[^>]+>", "", text).lower()).strip("-")


def inline(text):
    """the inline Markdown the two documents use: code, links, bold, italic"""
    out, pos = [], 0
    for m in re.finditer(r"`([^`]+)`", text):               # code spans are not looked into
        out.append(_inline_plain(text[pos:m.start()]))
        out.append("<code>" + html.escape(m.group(1)) + "</code>")
        pos = m.end()
    out.append(_inline_plain(text[pos:]))
    return "".join(out)


def _link(m):
    label, href = m.group(1), html.unescape(m.group(2))
    if href.startswith("#"):
        pass
    elif not re.match(r"[a-z]+:", href):                    # a file of the repository: its page on GitHub
        href = REPO + "/blob/main/" + href
    return f'<a href="{html.escape(href, quote=True)}">{label}</a>'


def _inline_plain(text):
    text = html.escape(text, quote=False)
    text = re.sub(r"\*\*(.+?)\*\*", r"<b>\1</b>", text)
    text = re.sub(r"(?<![\w*])\*(?!\s)(.+?)(?<!\s)\*(?![\w*])", r"<i>\1</i>", text)
    text = re.sub(r"\[([^\]]+)\]\(([^)\s]+)\)", _link, text)
    return re.sub(r"&lt;(https?://[^&\s]+)&gt;", r'<a href="\1">\1</a>', text)


def markdown(src):
    """KIDFM.md and DISCLAIMER.md as HTML: headings, paragraphs, lists, tables, quotes, code blocks"""
    lines, out, i = src.splitlines(), [], 0
    while i < len(lines):
        line = lines[i]
        if not line.strip():
            i += 1
        elif line.startswith("```"):
            j = i + 1
            while j < len(lines) and not lines[j].startswith("```"):
                j += 1
            out.append("<pre><code>" + html.escape("\n".join(lines[i + 1:j])) + "</code></pre>")
            i = j + 1
        elif m := re.match(r"(#{1,4}) (.*)", line):
            n, text = len(m.group(1)), inline(m.group(2))
            out.append(f'<h{n} id="{slug(text)}">{text}</h{n}>')
            i += 1
        elif line.startswith("|") and i + 1 < len(lines) and re.match(r"\|[\s:|-]+\|$", lines[i + 1].strip()):
            cells = lambda row: [c.strip() for c in row.strip().strip("|").split("|")]
            head, rows, j = cells(line), [], i + 2
            while j < len(lines) and lines[j].startswith("|"):
                rows.append(cells(lines[j]))
                j += 1
            t = ["<table>"]
            if any(head):
                t.append("<thead><tr>" + "".join(f"<th>{inline(c)}</th>" for c in head) + "</tr></thead>")
            t.append("<tbody>")
            t += ["<tr>" + "".join(f"<td>{inline(c)}</td>" for c in r) + "</tr>" for r in rows]
            out.append("\n".join(t + ["</tbody></table>"]))
            i = j
        elif line.startswith("- "):
            items = []
            while i < len(lines) and lines[i].startswith("- "):
                items.append(lines[i][2:])
                i += 1
            out.append("<ul>\n" + "\n".join(f"<li>{inline(x)}</li>" for x in items) + "\n</ul>")
        elif line.startswith(">"):
            quote = []
            while i < len(lines) and lines[i].startswith(">"):
                quote.append(lines[i].lstrip("> "))
                i += 1
            out.append("<blockquote><p>" + inline(" ".join(quote)) + "</p></blockquote>")
        else:
            para = []
            while i < len(lines) and lines[i].strip() and not re.match(r"(#{1,4} |\||- |>|```)", lines[i]):
                para.append(lines[i])
                i += 1
            out.append("<p>" + inline(" ".join(para)) + "</p>")
    return "\n".join(out)


def fill(template, values):
    for k, v in values.items():
        mark = "{{" + k + "}}"
        if mark not in template:
            raise SystemExit(f"the template must contain {mark}; update make_site.py")
        template = template.replace(mark, v)
    left = re.findall(r"\{\{[A-Z_]+\}\}", template)
    if left:
        raise SystemExit(f"the template has marks nothing fills: {sorted(set(left))}")
    return template


def main(pkg, version, out, emu=None):
    pkg, out = Path(pkg), Path(out)
    if emu is not None:
        emu = Path(emu)
        if not emu.is_file() or emu.read_bytes()[:4] != b"\0asm":
            raise SystemExit(f"{emu}: not a WebAssembly file (tools/build_emu.py makes it)")
    elif (ROOT / "build" / "emu" / "kidfm-emu.wasm").is_file():
        emu = ROOT / "build" / "emu" / "kidfm-emu.wasm"
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(r"FM-1_\d{3,14}", product):   # (kidfm: FM-1_54336; SLOOP and Felucca: FM-1_9xx)
        raise SystemExit(f"{pkg}: identity {product!r} is not an FM-1 package identity (FM-1_ and digits)")
    if b"FELUCCA-LOADER-1" not in raw:                      # (the marker of firmware/loader)
        raise SystemExit(f"{pkg}: no update loader in it")
    if not re.fullmatch(r"[0-9]+(\.[0-9]+)+", version):
        raise SystemExit(f"version {version!r}: digits and dots")
    name, sha = f"kidfm-{version}.fwsc", hashlib.sha256(raw).hexdigest()
    css = (HERE / "site.css").read_text(encoding="utf-8")
    common = {"CSS": css, "VERSION": version}
    if out.exists():
        shutil.rmtree(out)
    for d in ("install", "play", "manual", "disclaimer", "firmware", "img"):
        (out / d).mkdir(parents=True)
    (out / ".nojekyll").write_text("", encoding="utf-8")
    shutil.copy(pkg, out / "firmware" / name)
    for png in sorted((ROOT / "assets" / "kidfm").glob("*.png")):
        shutil.copy(png, out / "img" / png.name)

    page = fill((HERE / "index.html").read_text(encoding="utf-8"), {**common, "PKG_NAME": name, "SHA256": sha})
    (out / "index.html").write_text(page, encoding="utf-8")

    inst = fill((HERE / "install.html").read_text(encoding="utf-8"), {**common, "PKG_NAME": name, "SHA256": sha})
    lib = strip_module((ROOT / "web" / "fm1pkg.js").read_text(encoding="utf-8")) + "\n" + \
        strip_module((ROOT / "web" / "fm1ota.js").read_text(encoding="utf-8"))
    meta = json.dumps({"version": version, "product": product, "pkg": "../firmware/" + name, "sha256": sha})
    for mark, text in (("/*LIB*/", lib), ("/*META*/", meta)):
        if inst.count(mark) != 1:
            raise SystemExit(f"install.html must contain {mark} once; update make_site.py")
        inst = inst.replace(mark, text)
    (out / "install" / "index.html").write_text(inst, encoding="utf-8")

    (out / "play" / "index.html").write_text(fill((HERE / "play.html").read_text(encoding="utf-8"), common), encoding="utf-8")
    shutil.copy(HERE / "emu-worklet.js", out / "play" / "emu-worklet.js")
    if emu:
        shutil.copy(emu, out / "play" / "kidfm-emu.wasm")

    doc = (HERE / "page.html").read_text(encoding="utf-8")
    for d, src, title, desc in (
            ("manual", "KIDFM.md", "The kidfm manual", "Every control and screen of kidfm, the kid-friendly firmware for the M-VAVE FM-1."),
            ("disclaimer", "DISCLAIMER.md", "kidfm: disclaimer", "The risks of installing kidfm, its lack of warranty, and what it does not promise for children.")):
        body = markdown((ROOT / src).read_text(encoding="utf-8"))
        cur = ' aria-current="page"'
        (out / d / "index.html").write_text(
            fill(doc, {**common, "SOURCE": src, "TITLE": title, "DESCRIPTION": desc, "CONTENT": body,
                       "CUR_MANUAL": cur if d == "manual" else "", "CUR_DISCLAIMER": cur if d == "disclaimer" else ""}),
            encoding="utf-8")
    play = f"play ({emu.stat().st_size} B of firmware)" if emu else "play (no firmware: tools/build_emu.py)"
    print(f"site: {out}: index, install ({len(inst)} B), {play}, manual, disclaimer, firmware/{name} ({len(raw)} B, {product}, sha256 {sha})")


if __name__ == "__main__":
    if len(sys.argv) not in (4, 5):
        sys.exit(__doc__)
    main(*sys.argv[1:])
