// Optional visual treatments only. Discovery and ordering always come from the catalog.
const styles: Record<string, [string, string]> = {
  'ai-engineering': [
    'M12 2l2.6 7.4L22 12l-7.4 2.6L12 22l-2.6-7.4L2 12l7.4-2.6zM4 2v4M2 4h4',
    'Language models, agents and AI engineering courses.',
  ],
  databases: [
    'M4 6a8 3 0 1 0 16 0a8 3 0 1 0-16 0M4 6v12a8 3 0 0 0 16 0V6M4 12a8 3 0 0 0 16 0',
    'Storage engines, indexing, SQL and tuning.',
  ],
  dsa: [
    'M9 3h6v5H9zM3 16h6v5H3zM15 16h6v5h-6zM12 8v4M6 16v-4h12v4',
    'Algorithms, data structures and the deep-dive curriculum.',
  ],
  career: [
    'M3 7h18v13H3zM9 7V4h6v3M3 12h18M11 12v2h2v-2',
    'Interview preparation, job searches and résumé writing.',
  ],
  languages: [
    'M7 6l-6 6 6 6M17 6l6 6-6 6M14 3l-4 18',
    'Language features, runtimes and implementation details.',
  ],
  resources: [
    'M3 4h4v16H3zM10 4h3v16h-3zM16 5l3-1 4 15-3 1z',
    'Books, courses, syllabi and reading lists.',
  ],
  roadmaps: [
    'M3 5l6-2 6 3 6-2v15l-6 2-6-3-6 2zM9 3v15M15 6v15',
    'Study plans and learning paths across domains.',
  ],
  systems: [
    'M5 5h14v14H5zM9 9h6v6H9zM9 2v3m6-3v3M9 19v3m6-3v3M2 9h3m-3 6h3M19 9h3m-3 6h3',
    'Operating systems, networks, concurrency and security.',
  ],
  'system-design': [
    'M3 3h7v6H3zM14 15h7v6h-7zM7 9v9h7M17 15V6h-7',
    'Architecture patterns, APIs and distributed system case studies.',
  ],
  'software-design': [
    'M2 7l10-5 10 5-10 5zM2 12l10 5 10-5M2 17l10 5 10-5',
    'Object-oriented design, SOLID and design patterns.',
  ],
  'cloud-infrastructure-engineering-handbook': [
    'M6 19a5 5 0 0 1-1-10 7 7 0 0 1 13.5 1A4.5 4.5 0 0 1 18 19z',
    'Compute, networking, infrastructure and cloud architecture.',
  ],
  'enterprise-performance-engineering': [
    'M2 13h5l3-10 4 18 3-8h5',
    'Database performance, benchmarks and production diagnostics.',
  ],
}
const accents: Record<string, string> = {
  'ai-engineering': '#7c3aed',
  databases: '#b45309',
  dsa: '#2563eb',
  career: '#be123c',
  languages: '#c2410c',
  resources: '#475569',
  roadmaps: '#0369a1',
  systems: '#4338ca',
  'system-design': '#0d9488',
  'software-design': '#db2777',
  'cloud-infrastructure-engineering-handbook': '#0891b2',
  'enterprise-performance-engineering': '#4d7c0f',
}
export function domain(link: string) {
  return styles[link.split('/')[2]] ?? ['M2 5h7l2 2h11v13H2z', 'Browse notes, guides and subfolders.']
}
export function accent(link: string) {
  return accents[link.split('/')[2]] ?? 'var(--vp-c-brand-1)'
}
