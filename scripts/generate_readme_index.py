#!/usr/bin/env python3
"""Maintain engineering-brain README.md, domain README hubs, filename hygiene, and local links.

Usage:
    python3 scripts/generate_readme_index.py
    python3 scripts/generate_readme_index.py --update-hubs --lint-names --check-links
    python3 scripts/generate_readme_index.py --no-write --lint-names --check-links
"""
from __future__ import annotations

import argparse
import re
import sys
import urllib.parse
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
AUTO_MARKER = "<!-- auto-generated: generate_readme_index.py -->"
SKIP_DIRS = {".git", ".github", ".githooks", ".vscode", "__pycache__", ".venv", "node_modules", "assets"}
TOP_ORDER = [
    "roadmaps",
    "dsa",
    "systems",
    "databases",
    "system-design",
    "software-design",
    "languages",
    "ai-engineering",
    "career",
    "resources",
    "scripts",
]
CONTENT_SECTIONS = [s for s in TOP_ORDER if s != "scripts"]
SECTION_META = {
    "roadmaps": ("Roadmaps", "Master learning plans, trackers, and enterprise engineering roadmaps."),
    "dsa": ("DSA", "Algorithms, data structures, learning guides, and 68-week DSA deep dive."),
    "systems": ("Systems", "OS, networking, cloud, concurrency, and CS & Systems Engineering track (+ C++ labs)."),
    "databases": ("Databases", "Database fundamentals, internals, SQL, SQL Server guides, and Query Profiler."),
    "system-design": ("System Design", "High-level design: concepts, building blocks, architecture, APIs, and case studies."),
    "software-design": ("Software Design", "Low-level design: OOD, SOLID principles, design patterns, and LLD case studies."),
    "languages": ("Languages", "Language-specific notes and runtime internals (C# / .NET)."),
    "ai-engineering": ("AI Engineering", "LLM & agentic engineering notes and Anthropic / Databricks tracks."),
    "career": ("Career", "Resume guides, interview preparation, job search notes, and achievements."),
    "resources": ("Resources", "Study & reading backlog, books, external courses, CMU syllabi, and interview prep."),
    "scripts": ("Scripts", "Repository automation, note template, index generation, and link verification."),
}
SPECIAL_NAMES = {
    "ai-engineering": "AI Engineering",
    "career-and-swe": "Career & SWE",
    "ccar-p": "CCAR-P",
    "ccdv-p": "CCDV-P",
    "cs-and-systems-engineering": "CS & Systems Engineering",
    "deep-dive": "DSA Deep Dive",
    "agent-bricks-and-fundamentals": "Agent Bricks & Fundamentals",
}
ACRONYMS = {
    "ai": "AI",
    "api": "API",
    "bst": "BST",
    "ccaf": "CCAF",
    "ccar": "CCAR",
    "ccdv": "CCDV",
    "cmu": "CMU",
    "cs": "CS",
    "csharp": "C#",
    "dp": "DP",
    "dsa": "DSA",
    "genai": "GenAI",
    "hld": "HLD",
    "lld": "LLD",
    "ml": "ML",
    "mst": "MST",
    "ood": "OOD",
    "os": "OS",
    "p": "P",
    "rag": "RAG",
    "sql": "SQL",
    "sre": "SRE",
    "swe": "SWE",
}
SMALL_WORDS = {"and", "or", "in", "of", "the", "for", "to"}
ALLOWED_SPECIAL_FILENAMES = {
    "README.md",
    "AGENTS.md",
    "CLAUDE.md",
    "SKILL.md",
    ".gitignore",
}
# Known planned/unwritten placeholder links in imported roadmaps or demo commands
KNOWN_PLACEHOLDER_PATTERNS = (
    re.compile(r"^Day_9[2-8]_.*\.md$"),
    re.compile(r"^file:///tmp/"),
)


def humanize(name: str) -> str:
    if name.lower() in SPECIAL_NAMES:
        return SPECIAL_NAMES[name.lower()]
    words = re.sub(r"[-_]+", " ", name).strip().split()
    out = []
    for i, w in enumerate(words):
        lw = w.lower()
        if lw in ACRONYMS:
            out.append(ACRONYMS[lw])
        elif i > 0 and lw in SMALL_WORDS:
            out.append(lw)
        else:
            out.append(w.title())
    return " ".join(out)


def plural_notes(n: int) -> str:
    return f"{n} note" if n == 1 else f"{n} notes"


def count_md(path: Path) -> int:
    return sum(1 for p in path.rglob("*.md") if ".git" not in p.parts and p.name != "README.md")


def count_code(path: Path) -> int:
    return sum(1 for p in path.rglob("*") if p.is_file() and ".git" not in p.parts and p.suffix in {".cpp", ".py"})


def format_dir_count(path: Path) -> str:
    n_md = count_md(path)
    if n_md > 0:
        return plural_notes(n_md)
    n_code = count_code(path)
    if n_code > 0:
        return f"{n_code} lab" if n_code == 1 else f"{n_code} labs"
    return "0 notes"


def doc_title(path: Path) -> str:
    try:
        with path.open(encoding="utf-8") as f:
            for line in f:
                if line.startswith("# "):
                    return line[2:].strip().strip("*").strip()
    except OSError:
        pass
    return humanize(path.stem)


def find_entrypoint(folder: Path) -> Path | None:
    for name in ("README.md", "roadmap.md", "dsa-roadmap.md", "overview.md", "backlog.md"):
        cand = folder / name
        if cand.exists():
            return cand
    return None


def build_tree(root: Path, max_depth: int = 3) -> str:
    lines = ["engineering-brain/"]

    def walk(dp: Path, prefix: str = "", depth: int = 1):
        entries = sorted(
            [e for e in dp.iterdir() if e.is_dir() and e.name not in SKIP_DIRS and not e.name.startswith(".")],
            key=lambda e: (TOP_ORDER.index(e.name) if depth == 1 and e.name in TOP_ORDER else 999, e.name),
        )
        rel_dp = dp.relative_to(root).as_posix() if dp != root else ""
        if rel_dp == "dsa/deep-dive":
            phases = [e for e in entries if e.name.startswith("phase-")]
            others = [e for e in entries if not e.name.startswith("phase-")]
            for e in others:
                lines.append(f"{prefix}├── {e.name}/")
            if phases:
                lines.append(f"{prefix}└── {phases[0].name}/ … {phases[-1].name}/ ({len(phases)} phases)")
            return
        if rel_dp == "databases/query-profiler":
            phases = [e for e in entries if e.name.startswith("phase-")]
            if phases:
                lines.append(f"{prefix}└── {phases[0].name}/ … {phases[-1].name}/ ({len(phases)} phases)")
                return
        for i, e in enumerate(entries):
            last = i == len(entries) - 1
            branch, cont = ("└── ", "    ") if last else ("├── ", "│   ")
            lines.append(f"{prefix}{branch}{e.name}/")
            if depth < max_depth:
                walk(e, prefix + cont, depth + 1)

    walk(root)
    return "\n".join(lines) + "\n"


def build_index(root: Path) -> str:
    lines: list[str] = []
    lines.append("| Domain | Purpose | Notes |")
    lines.append("| :--- | :--- | ---: |")
    total_notes = 0
    for sec in TOP_ORDER:
        p = root / sec
        if not p.exists():
            continue
        _, desc = SECTION_META[sec]
        n = count_md(p)
        total_notes += n
        link = f"{sec}/README.md" if (p / "README.md").exists() else f"{sec}/"
        lines.append(f"| [`{sec}/`]({link}) | {desc} | {n} |")
    lines.append(f"| **Total** | | **{total_notes}** |")
    lines.append("")

    for sec in CONTENT_SECTIONS:
        sec_path = root / sec
        if not sec_path.exists():
            continue
        title, _ = SECTION_META[sec]
        lines.append(f"### {title}")
        lines.append("")

        top_mds = sorted(f for f in sec_path.iterdir() if f.is_file() and f.suffix == ".md" and f.name != "README.md")
        if top_mds:
            links = ", ".join(f"[{doc_title(f)}]({f.relative_to(root).as_posix()})" for f in top_mds)
            lines.append(f"- **Overview & Trackers** — {links}")

        subdirs = sorted(d for d in sec_path.iterdir() if d.is_dir() and d.name not in SKIP_DIRS)
        for d in subdirs:
            rel = d.relative_to(root).as_posix()
            entry = find_entrypoint(d)
            d_link = f"{rel}/README.md" if (d / "README.md").exists() else f"{rel}/"
            children = sorted(c for c in d.iterdir() if c.is_dir() and c.name not in SKIP_DIRS)
            if sec == "ai-engineering" and children:
                child_parts = []
                for c in children:
                    c_entry = find_entrypoint(c)
                    c_rel = c_entry.relative_to(root).as_posix() if c_entry else c.relative_to(root).as_posix() + "/"
                    child_parts.append(f"[{humanize(c.name)}]({c_rel}) ({count_md(c)})")
                lines.append(f"- **[{humanize(d.name)}]({d_link})** — " + ", ".join(child_parts))
            else:
                entry_note = f" · [Start here]({entry.relative_to(root).as_posix()})" if entry else ""
                lines.append(f"- **[{humanize(d.name)}]({d_link})** ({format_dir_count(d)}){entry_note}")
        lines.append("")

    return "\n".join(lines).rstrip() + "\n"


def can_write_hub(path: Path) -> bool:
    """Only write hub README.md if it doesn't exist yet or has our auto-generated marker."""
    if not path.exists():
        return True
    try:
        return AUTO_MARKER in path.read_text(encoding="utf-8")[:200]
    except OSError:
        return False


def render_domain_hub(folder: Path) -> str:
    """Render a concise Map of Content README.md for a top-level domain."""
    title = humanize(folder.name)
    rel_root = Path(*([".."] * len(folder.relative_to(ROOT).parts))).as_posix()
    lines = [
        AUTO_MARKER,
        f"# {title}",
        "",
        f"[← Back to Engineering Brain]({rel_root}/README.md)",
        "",
    ]

    direct_mds = sorted(f for f in folder.iterdir() if f.is_file() and f.suffix == ".md" and f.name != "README.md")
    if direct_mds:
        lines.append("## Notes")
        lines.append("")
        for f in direct_mds:
            lines.append(f"- [{doc_title(f)}]({f.name})")
        lines.append("")

    subdirs = sorted(d for d in folder.iterdir() if d.is_dir() and d.name not in SKIP_DIRS)
    for d in subdirs:
        n = count_md(d)
        sub_readme = d / "README.md"
        entry = find_entrypoint(d)
        heading_link = f"{d.name}/README.md" if sub_readme.exists() else f"{d.name}/"
        lines.append(f"## [{humanize(d.name)}]({heading_link}) ({format_dir_count(d)})")
        lines.append("")
        # For large directories (e.g. deep-dive, cs-and-systems-engineering, anthropic, databricks), link entrypoint + child dirs only
        if n > 60:
            if entry:
                lines.append(f"- **Start here:** [{doc_title(entry)}]({entry.relative_to(folder).as_posix()})")
            sub_children = sorted(c for c in d.iterdir() if c.is_dir() and c.name not in SKIP_DIRS)
            if len(sub_children) <= 20:
                for c in sub_children:
                    c_entry = find_entrypoint(c)
                    c_target = c_entry.relative_to(folder).as_posix() if c_entry else f"{c.relative_to(folder).as_posix()}/"
                    lines.append(f"- [{humanize(c.name)}]({c_target}) ({format_dir_count(c)})")
            else:
                lines.append(f"- Contains **{len(sub_children)}** sequential modules (`{sub_children[0].name}` → `{sub_children[-1].name}`).")
            lines.append("")
            continue

        # Otherwise list direct & nested markdown notes cleanly
        mds = sorted(p for p in d.rglob("*.md") if p.name != "README.md" and ".git" not in p.parts)
        for md in mds:
            rel = md.relative_to(folder).as_posix()
            lines.append(f"- [{doc_title(md)}]({rel})")
        lines.append("")

    return "\n".join(lines).rstrip() + "\n"


def update_hubs(root: Path) -> int:
    targets = [root / sec for sec in CONTENT_SECTIONS]
    written = 0
    for folder in targets:
        if not folder.exists():
            continue
        hub = folder / "README.md"
        if can_write_hub(hub):
            hub.write_text(render_domain_hub(folder), encoding="utf-8")
            written += 1
    return written


def lint_names(root: Path) -> int:
    """Enforce ASCII lowercase kebab-case naming & asset folder conventions."""
    issues: list[str] = []
    valid_seg = re.compile(r"^[a-z0-9]+(?:-[a-z0-9]+)*$")
    valid_code = re.compile(r"^[a-z0-9_]+$")

    for p in sorted(root.rglob("*")):
        rel = p.relative_to(root).as_posix()
        parts = rel.split("/")
        if parts[0] in (".git", ".github", ".githooks", ".vscode"):
            continue
        if "/lesson71-sample/" in f"/{rel}/":
            continue
        if p.is_dir():
            if p.name in ("images",):
                issues.append(f"Deprecated media folder (use assets/): {rel}")
            elif p.name == "resources" and len(parts) > 1:
                issues.append(f"Deprecated nested media folder (use assets/): {rel}")
            elif not valid_seg.match(p.name):
                issues.append(f"Non-kebab-case directory: {rel}")
            continue

        # Files
        if p.name in ALLOWED_SPECIAL_FILENAMES:
            continue
        if "." not in p.name:
            issues.append(f"Missing file extension: {rel}")
            continue
        stem, ext = p.stem, p.suffix
        if ext != ext.lower():
            issues.append(f"Uppercase file extension: {rel}")
        if ext in (".cpp", ".py"):
            if not valid_code.match(stem):
                issues.append(f"Non-snake_case code filename: {rel}")
        else:
            if not valid_seg.match(stem):
                issues.append(f"Non-kebab-case filename: {rel}")

    print(f"Filename lint: {len(issues)} issue(s).")
    for i in issues[:40]:
        print(f"  {i}")
    return len(issues)


def check_links(root: Path) -> int:
    link_re = re.compile(r'(!?\[[^\]]*\]\()(<[^>]+>|[^)\s]+(?:\s+[^)"\']+)*)(\s+"[^"]*")?(\))')
    broken: list[tuple[str, int, str]] = []
    ignored_placeholders = 0
    total = 0

    for p in sorted(root.rglob("*.md")):
        rel = p.relative_to(root).as_posix()
        if rel.startswith((".git/", ".github/")):
            continue
        text = p.read_text(encoding="utf-8", errors="ignore")
        in_fence = False
        fence = None
        for idx, line in enumerate(text.splitlines(), 1):
            s = line.lstrip()
            if s.startswith("```") or s.startswith("~~~"):
                ch = s[:3]
                if not in_fence:
                    in_fence, fence = True, ch
                elif s.startswith(fence):
                    in_fence, fence = False, None
                continue
            if in_fence:
                continue
            clean = re.sub(r"`[^`]+`", "", line)
            for m in link_re.finditer(clean):
                tgt = m.group(2).strip()
                if tgt.startswith("<") and tgt.endswith(">"):
                    tgt = tgt[1:-1].strip()
                if not tgt or tgt.startswith(("#", "http://", "https://", "mailto:", "data:", "javascript:")):
                    continue
                if tgt.startswith("'") and tgt.endswith("'"):
                    continue
                if any(pat.match(tgt) for pat in KNOWN_PLACEHOLDER_PATTERNS):
                    ignored_placeholders += 1
                    continue
                path_part = tgt.split("#", 1)[0]
                if not path_part:
                    continue
                decoded = urllib.parse.unquote(path_part)
                total += 1
                cand = (p.parent / decoded).resolve()
                if not cand.exists():
                    broken.append((rel, idx, tgt))

    print(
        f"Link check: {total} local links checked, {len(broken)} broken"
        + (f" ({ignored_placeholders} planned placeholders skipped)." if ignored_placeholders else ".")
    )
    for rel, idx, tgt in broken:
        print(f"  {rel}:{idx} -> {tgt}")
    return len(broken)


def render_readme(root: Path) -> str:
    return (
        "# Engineering Brain\n\n"
        "A personal software and AI engineering knowledge system organized **domain-first** for VS Code and standard GitHub Markdown.\n\n"
        "## Overview & Index\n\n"
        f"{build_index(root)}\n"
        "## Folder Structure\n\n"
        "```text\n"
        f"{build_tree(root)}"
        "```\n\n"
        "## Naming & Organization Conventions\n\n"
        "1. **Domain-first root:** Place every note and deep-dive curriculum inside its engineering domain (`dsa/`, `systems/`, `databases/`, `system-design/`, `software-design/`, `languages/`, `ai-engineering/`).\n"
        "2. **Lowercase `kebab-case`:** Use ASCII lowercase letters, digits, and hyphens for all folders and Markdown files (no spaces, colons `:`, or em-dashes `—`).\n"
        "3. **Zero-padded sequences:** Prefix ordered folders/files with `01-`, `week-01-`, `day-001-`, or `lesson-03-01-` so VS Code and GitHub sort them naturally.\n"
        "4. **Local assets:** Store images and PDFs in a sibling `assets/` directory and reference them via standard relative Markdown paths.\n"
        "5. **Standard Markdown only:** Avoid Obsidian-only syntax (`[[wikilinks]]`, `> [!note]+`); use standard headings, relative links, and GFM alerts.\n"
        "6. **New note template:** Start new notes from [`scripts/note-template.md`](scripts/note-template.md) with minimal YAML frontmatter.\n"
        "7. **Keep indexes & links healthy:**\n\n"
        "```bash\n"
        "python3 scripts/generate_readme_index.py --update-hubs --lint-names --check-links\n"
        "```\n"
    )


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--no-write", action="store_true", help="Run checks without modifying README files.")
    ap.add_argument("--update-hubs", action="store_true", help="Generate/update auto-generated domain README.md hubs.")
    ap.add_argument("--lint-names", action="store_true", help="Lint folder and file naming conventions.")
    ap.add_argument("--check-links", action="store_true", help="Audit all local Markdown links.")
    args = ap.parse_args()

    if not args.no_write:
        if args.update_hubs:
            n = update_hubs(ROOT)
            print(f"Updated {n} domain README hub(s).")
        readme = ROOT / "README.md"
        readme.write_text(render_readme(ROOT), encoding="utf-8")
        print(f"Updated {readme}")

    errors = 0
    if args.lint_names:
        errors += lint_names(ROOT)
    if args.check_links:
        errors += check_links(ROOT)

    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()
