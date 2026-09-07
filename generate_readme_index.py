#!/usr/bin/env python3
"""Regenerate README Structure + Topic Index from the filesystem. Usage: python generate_readme_index.py [README.md]"""
import os, re, sys

SKIP_DIRS = {".git", "__pycache__", ".venv", "node_modules", "assets"}
SKIP_FILES = {"README.md", "Roadmap.md"}  # ponytail: ceiling is top-level docs; add when index should include them
ACRONYMS = {"cs": "CS", "sql": "SQL", "api": "API", "ood": "OOD", "os": "OS", "dsa": "DSA", "cmu": "CMU"}


def humanize(name):
    name = re.sub(r"^\d+[-_]", "", name)  # strip 01- prefix
    words = re.sub(r"[-_]+", " ", name).strip().split()
    return " ".join(ACRONYMS.get(w.lower(), w.title()) for w in words)


def section_title(top):
    m = re.match(r"(\d+)[-_](.+)", top)
    return f"{m.group(1)} · {humanize(m.group(2))}" if m else humanize(top)


def doc_title(path):
    try:
        with open(path, encoding="utf-8") as f:
            for line in f:
                if line.startswith("# "):
                    return line[2:].strip()
    except OSError:
        pass
    return humanize(os.path.splitext(os.path.basename(path))[0])


def scan(root):
    me = os.path.basename(__file__)
    out = {}  # (section, sub) -> [(title, rel)]
    for dirpath, dirs, files in os.walk(root):
        dirs[:] = sorted(d for d in dirs if d not in SKIP_DIRS and not d.startswith("."))
        if "images" in dirs:  # collapse asset folders in index scan (tree handles display)
            pass
        for fn in sorted(files):
            if not fn.endswith(".md") or fn in SKIP_FILES or fn == me or fn.startswith("."):
                continue
            full = os.path.join(dirpath, fn)
            rel = os.path.relpath(full, root)
            parts = rel.split(os.sep)
            if len(parts) < 2:
                continue  # skip stray root-level md
            top, sub = parts[0], humanize(parts[1]) if len(parts) > 2 else None
            key = (section_title(top), sub or humanize(os.path.splitext(fn)[0]))
            out.setdefault(key, []).append((doc_title(full), rel))
    return out


def build_index(root):
    groups = scan(root)
    lines, cur = [], None
    for (sec, sub) in sorted(groups):
        if sec != cur:
            if cur is not None:
                lines.append("")
            lines += [f"### {sec}"]
            cur = sec
        links = ", ".join(f"[{t}]({p})" for t, p in groups[(sec, sub)])
        lines.append(f"- **{sub}** — {links}")
    return "\n".join(lines) + "\n"


def build_tree(root):
    me = os.path.basename(__file__)
    lines = [os.path.basename(os.path.abspath(root)) + "/"]
    def walk(dp, prefix=""):
        try:
            entries = sorted(os.scandir(dp), key=lambda e: (not e.is_dir(), e.name))
        except OSError:
            return
        skip_names = SKIP_DIRS | {me, "migrate_vault.py", "generate_readme_index.py"}
        entries = [e for e in entries if not e.name.startswith(".") and e.name not in skip_names]
        # collapse images/ and assets/ contents to one line
        shown = [e for e in entries if not (not e.is_dir() and os.path.basename(dp) in {"images", "assets"})]
        for i, e in enumerate(shown):
            last = i == len(shown) - 1
            branch, cont = ("└── ", "    ") if last else ("├── ", "│   ")
            if e.is_dir():
                lines.append(f"{prefix}{branch}{e.name}/")
                if e.name == "images":
                    continue
                walk(e.path, prefix + cont)
            elif e.name.endswith(".md"):
                lines.append(f"{prefix}{branch}{e.name}")
            elif i == 0 or True:
                pass  # skip non-md assets except images/ dir itself
        # ensure images/ placeholder appears even when its files were skipped
        if os.path.basename(dp) != "images" and any(e.is_dir() and e.name == "images" for e in entries):
            pass  # already listed via walk
    walk(root)
    # insert Roadmap.md right after root if present (cosmetic, matches original)
    if os.path.exists(os.path.join(root, "Roadmap.md")) and not any("Roadmap.md" in l for l in lines):
        lines.insert(1, "├── Roadmap.md")
    return "\n".join(lines) + "\n"


def replace_block(text, header, new_body):
    pat = re.compile(rf"(## {re.escape(header)}\s*\n)(.*?)(?=\n## |\Z)", re.S)
    m = pat.search(text)
    return pat.sub(lambda _: f"## {header}\n\n{new_body}", text, count=1) if m else text.rstrip() + f"\n\n## {header}\n\n{new_body}"


def main(readme="README.md"):
    root = os.path.dirname(os.path.abspath(readme))
    with open(readme, encoding="utf-8") as f:
        text = f.read()
    text = replace_block(text, "Structure", "```\n" + build_tree(root) + "```\n")
    text = replace_block(text, "Topic Index", build_index(root))
    with open(readme, "w", encoding="utf-8") as f:
        f.write(text)
    print(f"Updated {readme}")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "README.md")
