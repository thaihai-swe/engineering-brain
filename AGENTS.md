# Engineering Brain — Repository Guide

This repository (`engineering-brain`) is a personal software and AI engineering knowledge system optimized for **VS Code / IDE** browsing and standard GitHub-compatible Markdown.

## 1. Where Content Belongs

| Folder | Put Here | Do NOT Put Here |
| :--- | :--- | :--- |
| `roadmaps/` | Master learning roadmaps, multi-domain study plans, and trackers | Individual topic notes |
| `knowledge/` | Evergreen, atomic reference notes organized by discipline (`cs-fundamentals/`, `systems/`, `languages/`, `system-design/`, `databases/`, `ai-engineering/`) | Multi-week sequential courses or vendor exam prep |
| `tracks/` | Long-form sequential curricula (`cs-and-systems-engineering/`, `dsa-in-depth/`, `query-profiler/`) | Loose one-off reference notes |
| `certifications/` | Vendor-specific certification prep, labs, and exam guides (`anthropic/`, `databricks/`) | Vendor-agnostic reference concepts (distill those into `knowledge/`) |
| `career/` | Resume guides, interview prep, job search notes, and annual `achievements/` brag logs | Study notes |
| `inbox/` | Unprocessed captures, course syllabi, and reading/course backlogs | Finished evergreen notes |
| `scripts/` | Repo maintenance scripts (index generator, filename linter, link checker) | Learning notes |

## 2. Naming & Formatting Conventions

1. **Lowercase `kebab-case`** for all folders and Markdown files (ASCII only: `a-z`, `0-9`, `-`). Never use spaces, colons (`:`), em-dashes (`—`), or uppercase letters in paths (exceptions: `README.md`, `AGENTS.md`, `CLAUDE.md`, `SKILL.md`, and `.cpp` code files in `snake_case`).
2. **Zero-padded sequences** wherever order matters:
   - Modules/phases/pillars/weeks: `01-`, `phase-01-`, `pillar-01-`, `week-01-`
   - 100+ item tracks: `day-001-`
   - Nested numbered lessons: `lesson-03-01-`
3. **Local assets:** Store images, diagrams, and PDFs inside a sibling `assets/` directory (never `images/` or `resources/`), referenced with standard relative Markdown links.
4. **Minimal YAML frontmatter for new notes** (see `scripts/note-template.md`):
   ```yaml
   ---
   status: draft | learning | evergreen
   tags: [domain, topic]
   updated: YYYY-MM
   ---
   ```
5. **Formatting:** Follow `.github/skills/markdown-notes-formatter/SKILL.md` for Markdown visual polish and heading hierarchy.

## 3. Maintenance Commands

After adding, moving, or renaming notes, regenerate indexes and run hygiene checks:

```bash
python3 scripts/generate_readme_index.py --update-hubs --lint-names --check-links
```
