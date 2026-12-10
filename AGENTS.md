# Engineering Brain — Repository Guide

This repository (`engineering-brain`) is a personal software and AI engineering knowledge system organized **domain-first** for **VS Code** browsing and standard GitHub-compatible Markdown.

## 1. Where Content Belongs

| Folder | Put Here | Do NOT Put Here |
| :--- | :--- | :--- |
| `roadmaps/` | Master learning roadmaps, multi-domain study plans, and trackers (`software-engineering-career/`, `enterprise-engineering/`) | Individual topic notes |
| `dsa/` | Algorithms, data structures, DSA learning guides, and the 68-week `deep-dive/` curriculum | System design or OOD notes |
| `systems/` | OS, networking, concurrency, caching, cloud, performance, web fundamentals (single-topic notes live flat in `fundamentals/`), and `cs-and-systems-engineering/` (including C++ `labs/`) | Application-level HLD case studies |
| `databases/` | Database fundamentals, internals, SQL, `sql-server/` decision guides, and `query-profiling/` | General distributed systems notes |
| `system-design/` | High-level design (HLD): concepts, building blocks, architecture patterns, API design, case studies, frontend, and `decision-guides/` | Low-level OOP/OOD class design |
| `software-design/` | Low-level design (LLD): OOD, SOLID, design patterns, OOD case studies, and LLD `decision-guides/` (SOLID, DI/IoC, DDD) | Distributed HLD architecture |
| `languages/` | Language-specific notes and runtime internals (`csharp/`, and future languages) | Language-agnostic CS concepts |
| `ai-engineering/` | AI & agentic systems, LLM architecture, and vendor courses (`anthropic/`, `databricks/`) | Non-AI infrastructure notes |
| `career/` | Resume guides, behavioral/interview prep, job search notes, and annual `achievements/` brag logs | Technical study notes |
| `resources/` | Study & reading `study-and-reading-backlog.md`, `books/`, `courses/`, `cmu-courses/`, and external `interview-prep-trackers/` | Finished evergreen reference notes |
| `scripts/` | Repo maintenance scripts (index generator, filename linter, link checker, note template) | Learning notes |

Put topics, curricula, and vendor folders directly under their domain. Add another level only when it describes a meaningful subdivision, such as phases and weeks in a curriculum.

The root `README.md` links to domain READMEs. Domain READMEs link to notes and course entry points; course READMEs own the lesson order. Keep one canonical copy of each note and link to it from other collections. Keep distinct notes when they serve different purposes, such as an engine-agnostic SQL explanation and a SQL Server decision guide.

## 2. Naming & Formatting Conventions

1. **Lowercase `kebab-case`** for all folders and Markdown files (ASCII only: `a-z`, `0-9`, `-`). Never use spaces, colons (`:`), em-dashes (`—`), or uppercase letters in paths (exceptions: `README.md`, `AGENTS.md`, `CLAUDE.md`, `SKILL.md`, and `.cpp`/`.py` code files in `snake_case`).
2. **Zero-padded sequences** wherever order matters:
   - Modules/phases/pillars/weeks: `01-`, `phase-01-`, `pillar-01-`, `week-01-`
   - 100+ item tracks: `day-001-`
   - Nested numbered lessons: `lesson-03-01-`
3. **Local assets:** Store images, diagrams, and PDFs inside a sibling `assets/` directory (never `images/` or `resources/`), referenced with standard relative Markdown links.
4. **Standard Markdown only (VS Code & GitHub):** Never use Obsidian-only syntax (`[[wikilinks]]`, `> [!note]+` collapsible callouts). Use standard Markdown headings, relative links, and GFM alerts (`[!NOTE]`, `[!TIP]`, `[!IMPORTANT]`, `[!WARNING]`, `[!CAUTION]`).
5. **Minimal YAML frontmatter for new notes** (see `scripts/note-template.md`):
   ```yaml
   ---
   status: draft | learning | evergreen
   tags: [domain, topic]
   updated: YYYY-MM
   ---
   ```
6. **Formatting:** Follow `.github/skills/markdown-notes-formatter/SKILL.md` for Markdown visual polish and heading hierarchy.
7. **Filename budget:** keep note basenames at or under 60 characters (including `.md`) and full paths under 200 characters. In the `dsa/deep-dive/` curriculum, keep the `day-NNN-` prefix and shorten the slug to the core topic; do not repeat `week-NN-` inside the note name.

### Deliberate exceptions

- `ai-engineering/anthropic/ccar-p/05-practical-kit/lesson-07-01-sample-team-repo/lesson71-sample/` is a sample project fixture: its nesting (`CLAUDE.md`, `.claude/skills/`) is part of the example and is exempt from restructuring and naming rules.
- `dsa/deep-dive/.../week-59a-*` and `week-59b-*` split one curriculum week; renumbering would shift every later week, so the letter suffix is intentional.
- `ai-engineering/anthropic/ccar-p/` numbering jumps from `03-` to `05-` because `04-` is reserved; do not renumber sibling folders.

## 3. Maintenance Commands

After adding, moving, or renaming notes, regenerate indexes and run hygiene checks:

```bash
python3 scripts/generate_readme_index.py --update-hubs --lint-names --check-links
```
