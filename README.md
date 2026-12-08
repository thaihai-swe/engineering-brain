# Engineering Brain

A personal software and AI engineering knowledge system organized **domain-first** for VS Code and standard GitHub Markdown.

## Overview & Index

| Domain | Purpose | Notes |
| :--- | :--- | ---: |
| [`roadmaps/`](roadmaps/README.md) | Master learning plans, trackers, and enterprise engineering roadmaps. | 12 |
| [`dsa/`](dsa/README.md) | Algorithms, data structures, learning guides, and 68-week DSA deep dive. | 537 |
| [`systems/`](systems/README.md) | OS, networking, cloud, concurrency, and CS & Systems Engineering track (+ C++ labs). | 132 |
| [`databases/`](databases/README.md) | Database fundamentals, internals, SQL, SQL Server guides, and Query Profiler. | 60 |
| [`system-design/`](system-design/README.md) | High-level design: concepts, building blocks, architecture, APIs, and case studies. | 51 |
| [`software-design/`](software-design/README.md) | Low-level design: OOD, SOLID principles, design patterns, and LLD case studies. | 22 |
| [`languages/`](languages/README.md) | Language-specific notes and runtime internals (C# / .NET). | 6 |
| [`ai-engineering/`](ai-engineering/README.md) | LLM & agentic engineering notes and Anthropic / Databricks tracks. | 229 |
| [`career/`](career/README.md) | Resume guides, interview preparation, job search notes, and achievements. | 17 |
| [`resources/`](resources/README.md) | Study & reading backlog, books, external courses, CMU syllabi, and interview prep. | 45 |
| [`scripts/`](scripts/) | Repository automation, note template, index generation, and link verification. | 1 |
| **Total** | | **1112** |

### Roadmaps

- **[Career & SWE](roadmaps/career-and-swe/)** (4 notes)
- **[Enterprise Engineering](roadmaps/enterprise-engineering/README.md)** (8 notes) · [Start here](roadmaps/enterprise-engineering/README.md)

### DSA

- **[Algorithms](dsa/algorithms/)** (8 notes)
- **[Data Structures](dsa/data-structures/)** (10 notes)
- **[DSA Deep Dive](dsa/deep-dive/)** (514 notes) · [Start here](dsa/deep-dive/dsa-roadmap.md)
- **[Learning Guides](dsa/learning-guides/)** (5 notes)

### Systems

- **[Caching](systems/caching/)** (1 note)
- **[Cloud](systems/cloud/)** (1 note)
- **[Concurrency](systems/concurrency/)** (1 note)
- **[CS & Systems Engineering](systems/cs-and-systems-engineering/)** (123 notes) · [Start here](systems/cs-and-systems-engineering/roadmap.md)
- **[Networking](systems/networking/)** (2 notes)
- **[Operating Systems](systems/operating-systems/)** (2 notes)
- **[Performance](systems/performance/)** (1 note)
- **[Web Fundamentals](systems/web-fundamentals/)** (1 note)

### Databases

- **[Fundamentals](databases/fundamentals/)** (2 notes)
- **[Internals](databases/internals/)** (14 notes)
- **[Query Profiler](databases/query-profiler/README.md)** (20 notes) · [Start here](databases/query-profiler/README.md)
- **[SQL](databases/sql/)** (10 notes)
- **[SQL Server](databases/sql-server/)** (14 notes)

### System Design

- **[API](system-design/api/)** (6 notes)
- **[Architecture](system-design/architecture/)** (10 notes)
- **[Building Blocks](system-design/building-blocks/)** (15 notes)
- **[Case Studies](system-design/case-studies/)** (9 notes)
- **[Concepts](system-design/concepts/)** (10 notes) · [Start here](system-design/concepts/overview.md)
- **[Frontend](system-design/frontend/)** (1 note)

### Software Design

- **[Design Patterns](software-design/design-patterns/)** (1 note)
- **[OOD](software-design/ood/)** (21 notes)

### Languages

- **[C#](languages/csharp/)** (6 notes)

### AI Engineering

- **[Anthropic](ai-engineering/anthropic/)** — [CCAF](ai-engineering/anthropic/ccaf/README.md) (48), [CCAR-P](ai-engineering/anthropic/ccar-p/README.md) (69), [CCDV-P](ai-engineering/anthropic/ccdv-p/roadmap.md) (40)
- **[Databricks](ai-engineering/databricks/)** — [Agent Bricks & Fundamentals](ai-engineering/databricks/agent-bricks-and-fundamentals/README.md) (18), [GenAI Engineer](ai-engineering/databricks/genai-engineer/roadmap.md) (54)

### Career

- **Overview & Trackers** — [Experience & Accomplishments](career/experience.md)
- **[Achievements](career/achievements/)** (1 note)
- **[Interview](career/interview/)** (3 notes)
- **[Job Search](career/job-search/)** (3 notes)
- **[Resume](career/resume/)** (9 notes)

### Resources

- **Overview & Trackers** — [Study & Reading Backlog](resources/backlog.md)
- **[Books](resources/books/)** (8 notes)
- **[CMU Courses](resources/cmu-courses/)** (19 notes)
- **[Courses](resources/courses/)** (12 notes)
- **[Interview Prep](resources/interview-prep/)** (5 notes)

## Folder Structure

```text
engineering-brain/
├── roadmaps/
│   ├── career-and-swe/
│   └── enterprise-engineering/
├── dsa/
│   ├── algorithms/
│   ├── data-structures/
│   ├── deep-dive/
│   │   ├── plans/
│   │   └── phase-01-arrays-and-strings/ … phase-14-dp-opt-probabilistic-systems/ (14 phases)
│   └── learning-guides/
├── systems/
│   ├── caching/
│   ├── cloud/
│   ├── concurrency/
│   ├── cs-and-systems-engineering/
│   │   ├── 01-core-systems/
│   │   ├── 02-distributed-and-design/
│   │   ├── 03-modern-and-specialized/
│   │   └── labs/
│   ├── networking/
│   ├── operating-systems/
│   ├── performance/
│   └── web-fundamentals/
├── databases/
│   ├── fundamentals/
│   ├── internals/
│   │   ├── indexes/
│   │   ├── introduction/
│   │   ├── storage/
│   │   └── transactions/
│   ├── query-profiler/
│   │   └── phase-01-plan-fundamentals/ … phase-08-analytical-and-htap/ (8 phases)
│   ├── sql/
│   └── sql-server/
├── system-design/
│   ├── api/
│   ├── architecture/
│   ├── building-blocks/
│   │   ├── messaging-and-caching/
│   │   ├── storage/
│   │   └── traffic-and-control/
│   ├── case-studies/
│   ├── concepts/
│   └── frontend/
├── software-design/
│   ├── design-patterns/
│   └── ood/
│       └── case-studies/
├── languages/
│   └── csharp/
├── ai-engineering/
│   ├── anthropic/
│   │   ├── ccaf/
│   │   ├── ccar-p/
│   │   └── ccdv-p/
│   └── databricks/
│       ├── agent-bricks-and-fundamentals/
│       └── genai-engineer/
├── career/
│   ├── achievements/
│   ├── interview/
│   ├── job-search/
│   └── resume/
├── resources/
│   ├── books/
│   ├── cmu-courses/
│   │   ├── algorithms/
│   │   ├── databases-and-security/
│   │   └── systems-and-networking/
│   ├── courses/
│   └── interview-prep/
└── scripts/
```

## Naming & Organization Conventions

1. **Domain-first root:** Place every note and deep-dive curriculum inside its engineering domain (`dsa/`, `systems/`, `databases/`, `system-design/`, `software-design/`, `languages/`, `ai-engineering/`).
2. **Lowercase `kebab-case`:** Use ASCII lowercase letters, digits, and hyphens for all folders and Markdown files (no spaces, colons `:`, or em-dashes `—`).
3. **Zero-padded sequences:** Prefix ordered folders/files with `01-`, `week-01-`, `day-001-`, or `lesson-03-01-` so VS Code and GitHub sort them naturally.
4. **Local assets:** Store images and PDFs in a sibling `assets/` directory and reference them via standard relative Markdown paths.
5. **Standard Markdown only:** Avoid Obsidian-only syntax (`[[wikilinks]]`, `> [!note]+`); use standard headings, relative links, and GFM alerts.
6. **New note template:** Start new notes from [`scripts/note-template.md`](scripts/note-template.md) with minimal YAML frontmatter.
7. **Keep indexes & links healthy:**

```bash
python3 scripts/generate_readme_index.py --update-hubs --lint-names --check-links
```
