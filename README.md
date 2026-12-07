# Engineering Brain

A personal software and AI engineering knowledge system—separating evergreen reference notes (`knowledge/`), long-form curricula (`tracks/`), vendor certifications (`certifications/`), roadmaps (`roadmaps/`), career notes (`career/`), and staging (`inbox/`).

## Overview & Index

| Section | Purpose | Notes |
| :--- | :--- | ---: |
| [`roadmaps/`](roadmaps/README.md) | Master learning plans, trackers, and enterprise engineering roadmaps. | 12 |
| [`knowledge/`](knowledge/README.md) | Evergreen reference notes organized by engineering discipline. | 156 |
| [`tracks/`](tracks/README.md) | Long-form sequential curricula and multi-phase deep-dive programs. | 656 |
| [`certifications/`](certifications/README.md) | Vendor-specific certification prep, labs, and architecture kits. | 229 |
| [`career/`](career/README.md) | Resume guides, interview preparation, job search notes, and achievements. | 17 |
| [`inbox/`](inbox/README.md) | Unprocessed captures, university course syllabi, and reading/course backlog. | 44 |
| [`scripts/`](scripts/) | Repository automation, note template, index generation, and link verification. | 1 |
| **Total** | | **1115** |

### Roadmaps

- **Overview & Trackers** — [Architecture](roadmaps/architecture.md), [Khảo Sát Toàn Diện Hệ Thống Chương Trình Đào Tạo Khoa Học Máy Tính, Kỹ Nghệ Phần Mềm và Trí Tuệ Nhân Tạo tại Đại Học Carnegie Mellon](roadmaps/cmu-computing-course-offerings.md), [CMU Computer Science Curriculum & FAANG Software Engineering Roadmap: Complete Step-by-Step Learning Tracker](roadmaps/cmu-faang-step-by-step-learning-tracker.md), [FAANG SWE Roadmap — Complete Unified Master Edition](roadmaps/faang-swe-roadmap.md)
- **[Enterprise Engineering](roadmaps/enterprise-engineering/README.md)** (8 notes) · [Start here](roadmaps/enterprise-engineering/README.md)

### Knowledge Wiki

- **[AI Engineering](knowledge/ai-engineering/README.md)** (0 notes)
- **[CS Fundamentals](knowledge/cs-fundamentals/README.md)** (45 notes) — [`algorithms`](knowledge/cs-fundamentals/algorithms/), [`data-structures`](knowledge/cs-fundamentals/data-structures/), [`design-patterns`](knowledge/cs-fundamentals/design-patterns/), [`learning-guides`](knowledge/cs-fundamentals/learning-guides/), [`ood`](knowledge/cs-fundamentals/ood/)
- **[Databases](knowledge/databases/README.md)** (45 notes) — [`fundamentals`](knowledge/databases/fundamentals/), [`internals`](knowledge/databases/internals/), [`sql`](knowledge/databases/sql/)
- **[Languages](knowledge/languages/README.md)** (3 notes) — [`csharp`](knowledge/languages/csharp/)
- **[System Design](knowledge/system-design/README.md)** (50 notes) — [`api`](knowledge/system-design/api/), [`architecture`](knowledge/system-design/architecture/), [`building-blocks`](knowledge/system-design/building-blocks/), [`case-studies`](knowledge/system-design/case-studies/), [`concepts`](knowledge/system-design/concepts/), [`frontend`](knowledge/system-design/frontend/)
- **[Systems](knowledge/systems/README.md)** (13 notes) — [`caching`](knowledge/systems/caching/), [`cloud`](knowledge/systems/cloud/), [`concurrency`](knowledge/systems/concurrency/), [`networking`](knowledge/systems/networking/), [`operating-systems`](knowledge/systems/operating-systems/), [`performance`](knowledge/systems/performance/), [`web-fundamentals`](knowledge/systems/web-fundamentals/)

### Study Tracks

- **[CS & Systems Engineering](tracks/cs-and-systems-engineering/)** (123 notes) · [Start here](tracks/cs-and-systems-engineering/roadmap.md)
- **[DSA in Depth](tracks/dsa-in-depth/)** (514 notes) · [Start here](tracks/dsa-in-depth/dsa-roadmap.md)
- **[Query Profiler](tracks/query-profiler/README.md)** (19 notes) · [Start here](tracks/query-profiler/README.md)

### Certifications

- **[Anthropic](certifications/anthropic/)** — [CCAF](certifications/anthropic/ccaf/) (48), [CCAR-P](certifications/anthropic/ccar-p/README.md) (69), [CCDV-P](certifications/anthropic/ccdv-p/roadmap.md) (40)
- **[Databricks](certifications/databricks/)** — [Agent Bricks & Fundamentals](certifications/databricks/agent-bricks-and-fundamentals/) (18), [GenAI Engineer](certifications/databricks/genai-engineer/roadmap.md) (54)

### Career

- **Overview & Trackers** — [Experience & Accomplishments](career/experience.md)
- **[Achievements](career/achievements/)** (1 note)
- **[Interview](career/interview/)** (3 notes)
- **[Job Search](career/job-search/)** (3 notes)
- **[Resume](career/resume/)** (9 notes)

### Inbox

- **Overview & Trackers** — [all-cmu-course](inbox/all-cmu-course.md)
- **[CMU Courses](inbox/cmu-courses/)** (18 notes)
- **[Tasks](inbox/tasks/README.md)** (25 notes) · [Start here](inbox/tasks/README.md)

## Folder Structure

```text
engineering-brain/
├── roadmaps/
│   └── enterprise-engineering/
├── knowledge/
│   ├── ai-engineering/
│   ├── cs-fundamentals/
│   │   ├── algorithms/
│   │   ├── data-structures/
│   │   ├── design-patterns/
│   │   ├── learning-guides/
│   │   └── ood/
│   ├── databases/
│   │   ├── fundamentals/
│   │   ├── internals/
│   │   └── sql/
│   ├── languages/
│   │   └── csharp/
│   ├── system-design/
│   │   ├── api/
│   │   ├── architecture/
│   │   ├── building-blocks/
│   │   ├── case-studies/
│   │   ├── concepts/
│   │   └── frontend/
│   └── systems/
│       ├── caching/
│       ├── cloud/
│       ├── concurrency/
│       ├── networking/
│       ├── operating-systems/
│       ├── performance/
│       └── web-fundamentals/
├── tracks/
│   ├── cs-and-systems-engineering/
│   │   ├── pillar-01-computer-architecture/
│   │   ├── pillar-02-operating-systems/
│   │   ├── pillar-03-networking-and-web-protocols/
│   │   ├── pillar-04-database-internals/
│   │   ├── pillar-05-distributed-systems-and-consensus/
│   │   ├── pillar-06-high-level-system-design/
│   │   ├── pillar-07-low-level-system-design/
│   │   ├── pillar-08-linux-systems-and-observability/
│   │   ├── pillar-09-behavioral-and-leadership/
│   │   ├── pillar-10-ai-and-ml-infrastructure/
│   │   ├── pillar-11-cloud-native-and-kubernetes/
│   │   ├── pillar-12-security-and-cryptography/
│   │   ├── pillar-13-compilers-and-runtimes/
│   │   ├── pillar-14-ultra-low-latency/
│   │   └── pillar-15-browser-engines/
│   ├── dsa-in-depth/
│   │   └── week-01-… to week-68-advanced-approximation-lp-relaxations-heuristics-and-parameterized-complexity/ (69 weekly modules)
│   └── query-profiler/
│       ├── phase-01-plan-fundamentals/
│       ├── phase-02-physical-operators/
│       ├── phase-03-optimizer-and-cardinality/
│       ├── phase-04-runtime-and-storage/
│       ├── phase-05-physical-design-and-rewriting/
│       ├── phase-06-transactions-and-concurrency/
│       └── phase-07-reliability-and-scalability/
├── certifications/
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
├── inbox/
│   ├── cmu-courses/
│   └── tasks/
└── scripts/
```

## Naming & Organization Conventions

1. **Wiki vs. Courses:** Put atomic, evergreen reference notes in `knowledge/`; put multi-week curricula in `tracks/`; put vendor exam tracks in `certifications/`.
2. **Lowercase `kebab-case`:** Use ASCII lowercase letters, digits, and hyphens for all folders and Markdown files (no spaces, colons `:`, or em-dashes `—`).
3. **Zero-padded sequences:** Prefix ordered folders/files with `01-`, `week-01-`, `day-001-`, or `lesson-03-01-` so VS Code and GitHub sort them naturally.
4. **Local assets:** Store images and PDFs in a sibling `assets/` directory and reference them via standard relative Markdown paths.
5. **New note template:** Start new notes from [`scripts/note-template.md`](scripts/note-template.md) with minimal YAML frontmatter.
6. **Keep indexes & links healthy:**

```bash
python3 scripts/generate_readme_index.py --update-hubs --lint-names --check-links
```
