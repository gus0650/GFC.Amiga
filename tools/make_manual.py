#!/usr/bin/env python3
"""Builds the PDF manual: dist/GFC.Amiga-Manual-v<VERSION>.pdf

The chapters are the repository's own Markdown files (README.md, docs/*.md,
CHANGELOG.md), plus an examples chapter made from the examples table in
README.md with a screenshot per example from docs/manual/screens/<name>.png.
Needs pandoc and Google Chrome (or Chromium), which prints the HTML to PDF.
Run from the repository root: make manual. CHROME=<path> picks the browser.
"""
import os, re, shutil, subprocess, sys, datetime

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build", "manual")
SCREENS = os.path.join(ROOT, "docs", "manual", "screens")
AUTHOR = "Gustaf Stechmann"

# (file, chapter title) in manual order; None keeps the file's own title
CHAPTERS = [
    ("README.md", "Overview"),
    ("docs/setup-windows.md", None),
    ("docs/emulator.md", None),
    ("docs/retrocoding-ide.md", None),
    ("docs/api.md", None),
    (None, "Examples"),                    # generated
    ("docs/disk-images.md", None),
    ("docs/web-player.md", None),
    ("docs/hardware-notes.md", None),
    ("docs/testing.md", None),
    ("docs/developing.md", None),
    ("CHANGELOG.md", None),
]

def read(path):
    with open(os.path.join(ROOT, path), encoding="utf-8") as f:
        return f.read()

def retitle(md, title):
    """Replace the first '# ...' heading."""
    return re.sub(r"^# .*$", "# " + title, md, count=1, flags=re.M)

def drop_section(md, name):
    """Remove a '## name' section up to the next '## ' heading."""
    return re.sub(r"^## " + re.escape(name) + r"\n.*?(?=^## |\Z)", "", md, flags=re.M | re.S)

def unlink(md):
    """Links to other files mean nothing in a PDF: keep only their text.
    Web links (http...) and anchors stay."""
    return re.sub(r"\[([^\]]+)\]\((?!https?:|#)[^)]*\)", r"\1", md)

def example_rows():
    """Rows of the examples table in README.md: (name, description)."""
    rows = []
    for line in read("README.md").splitlines():
        m = re.match(r"\|\s*\[`(\d\d_\w+)`\]\([^)]*\)\s*\|\s*(.*?)\s*\|\s*$", line)
        if m:
            rows.append((m.group(1), m.group(2)))
    return sorted(rows)

def examples_chapter():
    out = ["# Examples", "",
           "Every example is one `main.c` in `examples/<name>/`. Build one with "
           "`make EX=<name>`, or a bootable disk with `make hdf EX=<name> GAME=<Name>`. "
           "`make menu` puts all of them on one HDF with a start menu. "
           "The pictures are screenshots on the AROS ROM (A500, PAL).", ""]
    for name, text in example_rows():
        out.append('<div class="example">')
        out.append("")
        out.append("## " + name)
        out.append("")
        out.append(text)
        out.append("")
        shot = os.path.join(SCREENS, name + ".png")
        if os.path.exists(shot):
            out.append('<img src="file://%s" alt="%s">' % (shot, name))
        else:
            out.append("*No screenshot: this example has no picture of its own.*")
        out.append("")
        out.append("</div>")
        out.append("")
    return "\n".join(out)

def cover(version, date):
    pics = "".join('<img src="file://%s">' % os.path.join(SCREENS, n + ".png")
                   for n in ("01_copper", "04_bobs", "10_dualpf", "20_particles", "19_playfields", "23_circles")
                   if os.path.exists(os.path.join(SCREENS, n + ".png")))
    return """<div class="cover">
<div class="cover-title">GFC.Amiga</div>
<div class="cover-sub">A C game library for the Amiga 500, built with vbcc<br>Manual</div>
<div class="cover-author">by %s</div>
<div class="cover-grid">%s</div>
<div class="cover-ver">Version %s &middot; %s</div>
</div>""" % (AUTHOR, pics, version, date)

def find_chrome():
    env = os.environ.get("CHROME")
    if env:
        return env
    for name in ("google-chrome", "chromium", "chromium-browser", "chrome"):
        p = shutil.which(name)
        if p:
            return p
    for p in (r"C:\Program Files\Google\Chrome\Application\chrome.exe",
              r"C:\Program Files (x86)\Google\Chrome\Application\chrome.exe",
              "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"):
        if os.path.exists(p):
            return p
    sys.exit("make_manual: Chrome not found; set CHROME=<path to chrome>")

def main():
    version = read("VERSION").strip()
    date = datetime.date.today().isoformat()
    os.makedirs(BUILD, exist_ok=True)
    os.makedirs(os.path.join(ROOT, "dist"), exist_ok=True)

    parts = []
    for path, title in CHAPTERS:
        if path is None:
            parts.append(examples_chapter())
            continue
        md = read(path)
        if path == "README.md":
            md = drop_section(md, "Examples")
            md = drop_section(md, "Documentation")
        if title:
            md = retitle(md, title)
        parts.append(unlink(md))
    src = os.path.join(BUILD, "manual.md")
    with open(src, "w", encoding="utf-8") as f:
        f.write("\n\n".join(parts))

    html = os.path.join(BUILD, "manual.html")
    css = os.path.join(ROOT, "docs", "manual", "manual.css")
    subprocess.run(["pandoc", src, "-f", "gfm+raw_html", "-t", "html5", "-s",
                    "--toc", "--toc-depth=2", "--number-sections",
                    "--metadata", "title=GFC.Amiga Manual",
                    "--metadata", "author=" + AUTHOR,
                    "--metadata", "pagetitle=GFC.Amiga Manual",
                    "-c", "file://" + css, "-o", html], check=True)
    # pandoc's own title block would repeat the cover: replace it with the cover
    with open(html, encoding="utf-8") as f:
        h = f.read()
    h = re.sub(r'<header id="title-block-header">.*?</header>', cover(version, date), h, flags=re.S)
    with open(html, "w", encoding="utf-8") as f:
        f.write(h)

    pdf = os.path.join(ROOT, "dist", "GFC.Amiga-Manual-v%s.pdf" % version)
    subprocess.run([find_chrome(), "--headless", "--disable-gpu", "--no-sandbox",
                    "--allow-file-access-from-files", "--no-pdf-header-footer",
                    "--print-to-pdf=" + pdf, "file://" + html],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    print(pdf)

if __name__ == "__main__":
    sys.exit(main())
