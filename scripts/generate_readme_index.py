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
    "Cloud & Infrastructure Engineering Handbook",
    "databases",
    "enterprise-performance-engineering",
    "system-design",
    "software-design",
    "languages",
    "ai-engineering",
    "career",
    "resources",
]
SECTION_META = {
    "roadmaps": ("Roadmaps", "Master learning plans, trackers, and enterprise engineering roadmaps."),
    "dsa": ("DSA", "Algorithms, data structures, learning guides, and 68-week DSA deep dive."),
    "systems": ("Systems", "OS, networking, security, concurrency, and CS & Systems Engineering track (+ C++ labs)."),
    "Cloud & Infrastructure Engineering Handbook": (
        "Cloud & Infrastructure Engineering Handbook",
        "Cloud architecture, Kubernetes, networking, IAM, FinOps, data platform, and integration-review decision guides.",
    ),
    "databases": ("Databases", "Database fundamentals, internals, SQL, SQL Server guides, and query profiling."),
    "enterprise-performance-engineering": (
        "Enterprise Performance Engineering",
        "Phases 01-08 curriculum, lessons, labs, projects, runbooks, and decision guides for production data platforms.",
    ),
    "system-design": ("System Design", "High-level design: concepts, building blocks, architecture, APIs, and case studies."),
    "software-design": ("Software Design", "Low-level design: OOD, SOLID principles, design patterns, and LLD case studies."),
    "languages": ("Languages", "Language-specific notes and runtime internals (C# / .NET)."),
    "ai-engineering": ("AI Engineering", "LLM & agentic engineering notes and Anthropic / Databricks tracks."),
    "career": ("Career", "Resume guides, interview preparation, job search notes, and achievements."),
    "resources": ("Resources", "Study & reading backlog, books, external courses, CMU syllabi, and interview prep."),
}
SPECIAL_NAMES = {
    "ai-engineering": "AI Engineering",
    "software-engineering-career": "Software Engineering & Career",
    "sql-server": "SQL Server",
    "02-generative-ai": "02 Generative AI",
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
    for name in ("README.md", "roadmap.md", "dsa-roadmap.md", "system-design-overview.md", "overview.md"):
        cand = folder / name
        if cand.exists() and cand.stat().st_size > 0:
            return cand
    return None


def build_index(root: Path) -> str:
    lines = ["| Domain | What belongs here |", "| :--- | :--- |"]
    for domain in TOP_ORDER:
        folder = root / domain
        if folder.is_dir():
            title, description = SECTION_META[domain]
            link = urllib.parse.quote(folder_link(folder, root), safe="/")
            lines.append(f"| [{title}]({link}) | {description} |")
    return "\n".join(lines) + "\n"


def can_write_hub(path: Path) -> bool:
    """Only write hub README.md if it doesn't exist yet or has our auto-generated marker."""
    if not path.exists():
        return True
    try:
        return AUTO_MARKER in path.read_text(encoding="utf-8")[:200]
    except OSError:
        return False


def content_dirs(folder: Path) -> list[Path]:
    return sorted(p for p in folder.iterdir() if p.is_dir() and p.name not in SKIP_DIRS and not p.name.startswith("."))


def folder_link(folder: Path, origin: Path) -> str:
    entry = find_entrypoint(folder)
    if entry:
        return entry.relative_to(origin).as_posix()
    return folder.relative_to(origin).as_posix() + "/"


def render_domain_hub(folder: Path) -> str:
    """List notes for small collections and link to entry points for large tracks."""
    lines = [AUTO_MARKER, f"# {humanize(folder.name)}", "", "[← Back to Engineering Brain](../README.md)", ""]

    direct_mds = sorted(f for f in folder.glob("*.md") if f.name != "README.md")
    if direct_mds:
        lines.extend(["## Notes", ""])
        for md in direct_mds:
            lines.append(f"- [{doc_title(md)}]({md.name})")
        lines.append("")

    for child in content_dirs(folder):
        entry = find_entrypoint(child)
        target = folder_link(child, folder)
        lines.extend([f"## [{humanize(child.name)}]({target}) ({format_dir_count(child)})", ""])
        if entry and entry.name == "README.md":
            continue
        if count_md(child) > 60:
            if entry:
                lines.append(f"- **Start here:** [{doc_title(entry)}]({target})")
            for subfolder in content_dirs(child):
                lines.append(f"- [{humanize(subfolder.name)}]({folder_link(subfolder, folder)}) ({format_dir_count(subfolder)})")
        else:
            for md in sorted(child.rglob("*.md")):
                if md.name != "README.md":
                    lines.append(f"- [{doc_title(md)}]({md.relative_to(folder).as_posix()})")
        lines.append("")
    return "\n".join(lines).rstrip() + "\n"


def update_hubs(root: Path) -> int:
    written = 0
    for sec in TOP_ORDER:
        domain = root / sec
        if not domain.is_dir():
            continue
        hub = domain / "README.md"
        if can_write_hub(hub):
            hub.write_text(render_domain_hub(domain), encoding="utf-8")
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
        if parts[0] in (".git", ".github", ".githooks", ".vscode", "website", "books-page"):
            continue
        if parts[0].endswith(" Handbook"):
            continue
        if any(part.startswith(".") for part in parts):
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
        if rel.startswith((".git/", ".github/", "website/")):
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
        "A domain-first software, systems, and AI engineering knowledge base. "
        "The notes double as a local VS Code workspace and a static VitePress library with search, diagrams, and a standalone books shelf.\n\n"
        "## Browse by domain\n\n"
        f"{build_index(root)}\n"
        "## Read, publish, and maintain\n\n"
        "- [Website guide](website/README.md): VitePress library, search, local preview, verification, and GitHub Pages deployment.\n"
        "- [Standalone HTML books](books-page/): trusted slide decks shown on the website Books shelf.\n"
        "- [Repository guide](AGENTS.md): where content belongs, naming rules, publication boundaries, and maintenance commands.\n"
        "- [New note template](scripts/note-template.md)\n"
    )


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--no-write", action="store_true", help="Run checks without modifying README files.")
    ap.add_argument("--update-hubs", action="store_true", help="Generate/update domain README.md hubs.")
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
