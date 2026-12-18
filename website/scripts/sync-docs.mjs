import fs from 'node:fs'
import { publishBooks } from './books.mjs'
import path from 'node:path'
import { execFileSync } from 'node:child_process'
import matter from 'gray-matter'
import MarkdownIt from 'markdown-it'
import alerts from 'markdown-it-github-alerts'
import tasks from 'markdown-it-task-lists'
import { katex } from '@mdit/plugin-katex'
import hljs from 'highlight.js'
import { mathFallback } from './math.mjs'
import Slugger from 'github-slugger'

const base = process.env.SITE_BASE || '/Learning-Notebooks/'
const files = execFileSync('git', ['-C', '..', 'ls-files', '-co', '--exclude-standard', '-z'], {
  encoding: 'utf8',
})
  .split('\0')
  .filter(Boolean)
// git ls-files includes new notes locally but never follows ignored paths or symlinks.
const excluded =
  /\.private\.|(^|\/)(?:[._][^/]*|website|scripts|node_modules|private|personal|maintenance|achievements|experience-and-accomplishments|agents|claude|skill|gemini|copilot-instructions)(?:[.-][^/]*)?(?:\/|$)/i
const eligible = files.filter(
  (f) =>
    f.includes('/') && !excluded.test(f) && fs.existsSync('../' + f) && fs.lstatSync('../' + f).isFile(),
)
const pages = new Map(),
  dirs = new Map(),
  assets = new Set(),
  anchors = [],
  broken = new Set()
const slug = (s) =>
  s
    .toLowerCase()
    .replace(/[^a-z0-9/]+/g, '-')
    .replace(/-+$/, '')
const label = (s) =>
  path
    .basename(s)
    .replace(/\.md$/, '')
    .replaceAll('-', ' ')
    .replace(/\b\w/g, (c) => c.toUpperCase())
    .replace(/\b(Ai|Dsa|Sql|Cmu)\b/g, (w) => w.toUpperCase())
const item = ({ text, link }) => ({ text, link })
function write(file, content) {
  fs.mkdirSync(path.dirname(file), { recursive: true })
  fs.writeFileSync(file, content)
}
for (const dir of ['src/docs', 'src/public', '.generated'])
  fs.rmSync(dir, { recursive: true, force: true })
publishBooks(eligible, write)
function folder(name) {
  if (!dirs.has(name)) {
    const parent = name.includes('/') ? folder(path.dirname(name)) : null
    const dir = {
      name,
      parent,
      text: label(name),
      link: `/docs/${slug(name)}/`,
      children: [],
      notes: [],
      count: 0,
    }
    parent?.children.push(dir)
    dirs.set(name, dir)
  }
  return dirs.get(name)
}
for (const file of eligible.sort()) {
  if (!file.endsWith('.md')) continue
  const { data, content } = matter.read('../' + file, {
    engines: {
      javascript: () => {
        throw Error(`Executable frontmatter not permitted: ${file}`)
      },
    },
  })
  if (data.private || data.publish === false) continue
  const dir = folder(path.dirname(file))
  const title = content
    .match(/^#[ \t]+(.+)$/m)?.[1]
    .replace(/[*`]/g, '')
    .trim()
  const hub = path.basename(file) === 'README.md'
  const page = {
    file,
    content,
    text: title || (hub ? dir.text : label(file)),
    link: dir.link + (hub ? '' : slug(path.basename(file, '.md')) + '/'),
    ids: new Set(),
  }
  if (hub) dir.hub = page
  else dir.notes.push(page)
  pages.set(file, page)
  for (let d = dir; d; d = d.parent) d.count++
}
for (const file of eligible.filter((f) => f.endsWith('.cpp'))) {
  const dir = folder(path.dirname(file))
  dir.downloads ??= []
  dir.downloads.push(file)
  assets.add(file)
}
const roots = [...dirs.values()].filter((d) => !d.parent).sort((a, b) => a.text.localeCompare(b.text))
// Traverse the same tree as the sidebar so adjacent lessons cross week boundaries.
function readingOrder(dir) {
  return [dir.hub || dir, ...dir.notes, ...dir.children.flatMap(readingOrder)]
}
for (const root of roots) {
  const order = readingOrder(root)
  order.forEach((page, i) => {
    page.prev = i ? item(order[i - 1]) : false
    page.next = order[i + 1] ? item(order[i + 1]) : false
  })
}
const md = new MarkdownIt({ linkify: true })
  .use(alerts)
  .use(tasks)
  .use(katex, { delimiters: 'all', mathFence: true, logger: () => 'ignore', output: 'htmlAndMathml' })
  .use(mathFallback)
// Normalize a tab in place of a TeX command's leading \\t before delimiter matching.
md.core.ruler.before('inline', 'tex-tabs', (state) => {
  for (const token of state.tokens)
    if (token.type === 'inline') token.content = token.content.replace(/\$\t(?=ext\{)/g, '$\\t')
})
const esc = md.utils.escapeHtml
// Allow disclosure widgets and basic formatting, never compile note HTML as Vue.
md.inline.ruler.before('escape', 'safe_tag', (state, silent) => {
  const tag = state.src
    .slice(state.pos)
    .match(
      /^<\/?(?:details|summary|br|sup|sub|kbd|b|i|strong|em|del|mark|table|tr|td|th|tbody|thead)\s*\/?>/i,
    )?.[0]
  if (!tag) return false
  if (!silent) state.push('html_inline', '', 0).content = tag
  state.pos += tag.length
  return true
})
let diagrams = 0
md.renderer.rules.fence = (tokens, i) => {
  const { info, content } = tokens[i],
    lang = info.trim().split(/\s/)[0].toLowerCase()
  if (lang === 'mermaid') {
    diagrams++
    return `<figure class="diagram" data-pagefind-ignore><pre>${esc(content)}</pre></figure>`
  }
  const code = hljs.getLanguage(lang)
    ? hljs.highlight(content, { language: lang, ignoreIllegals: true }).value
    : esc(content)
  return `<div class="language-code"><button class="copy" title="Copy code" aria-label="Copy code"></button><span class="lang">${esc(lang)}</span><pre><code>${code}</code></pre></div>`
}
function resolve(url, page) {
  if (/^(?:\w+:|\/\/)/.test(url)) return url
  const [, raw, suffix] = url.match(/^([^?#]*)(.*)$/)
  const file = raw ? path.resolve('/', path.dirname(page.file), decodeURI(raw)).slice(1) : page.file
  if (file === 'README.md' || !file) return base + (suffix === '#browse-by-domain' ? '#library' : '')
  const dest = pages.get(file) || dirs.get(file)
  if (dest) {
    if (dest.link !== page.link && !page.file.endsWith('/README.md')) {
      if (!incoming.has(dest.link)) incoming.set(dest.link, new Map())
      incoming.get(dest.link).set(page.link, item(page))
    }
    if (suffix.startsWith('#') && suffix.length > 1)
      anchors.push([page.file, dest.hub || dest, decodeURIComponent(suffix.slice(1))])
    return raw ? base + dest.link.slice(1) + suffix : suffix
  }
  if (eligible.includes(file) && /\.(png|jpe?g|svg|gif|webp|pdf|cpp)$/i.test(file)) {
    assets.add(file)
    return base + 'files/' + encodeURI(file) + suffix
  }
  if (!excluded.test(file) && !files.includes(file)) broken.add(page.file + ' -> ' + url)
  return null
}
md.core.ruler.push('routes', (state) => {
  const page = state.env,
    slugs = new Slugger()
  for (const [i, t] of state.tokens.entries()) {
    if (t.type === 'heading_open') {
      const inline = state.tokens[i + 1]
      const id = slugs.slug(inline.children.map((c) => c.content).join(''))
      t.attrSet('id', id)
      page.ids.add(id)
      const a = new state.Token('html_inline', '', 0)
      a.content = `<a class="header-anchor" href="#${esc(id)}" aria-label="Link to section"></a>`
      inline.children.unshift(a)
    }
    for (const c of t.children || []) {
      const key = c.type === 'link_open' ? 'href' : c.type === 'image' ? 'src' : null
      if (!key) continue
      const url = resolve(c.attrGet(key), page)
      if (url) c.attrSet(key, url)
      else c.attrs = c.attrs.filter(([name]) => name !== key)
      if (key === 'src') {
        if (url) c.attrSet('loading', 'lazy')
        else c.hidden = true
      }
    }
  }
})
// Resolve all last edits in one history walk rather than spawning Git per page.
const dates = new Map()
const history = execFileSync('git', ['-C', '..', 'log', '--format=%as', '--name-only', '--', '*.md'], {
  encoding: 'utf8',
  maxBuffer: 64 * 1024 * 1024,
})
let date
for (const line of history.split('\n')) {
  if (/^\d{4}-\d{2}-\d{2}$/.test(line)) date = line
  else if (line && !dates.has(line)) dates.set(line, date)
}
function directory(dir, list) {
  const rows = list.map(
    (p) =>
      `<li><a href="${base + p.link.slice(1)}"><span>${esc(p.text)}</span><small>${p.file ? 'Note' : p.count ? `${p.count} notes` : 'Folder'} →</small></a></li>`,
  )
  return `<h1>${esc(dir.text)}</h1><p>${dir.children.length} folders · ${dir.notes.length} notes here</p><ul class="directory">${rows.join('')}</ul>`
}
const routes = new Set()
const metadata = new Map()
const incoming = new Map()
for (const dir of dirs.values()) {
  const crumbs = []
  for (let d = dir; d; d = d.parent) crumbs.unshift(item(d))
  const list = [...dir.notes, ...dir.children]
  const sequence = [dir.hub || dir, ...dir.notes]
  for (const [i, page] of sequence.entries()) {
    if (routes.has(page.link)) throw Error('Duplicate route ' + page.link)
    routes.add(page.link)
    const front = { title: page.text, crumbs, prev: page.prev, next: page.next }
    let html
    if (page.file) {
      let source = page.content.replace(/^<!-- auto-generated: .*? -->/, '')
      if (page.file === 'career/README.md')
        source = source.replace(/^.*\]\((?:achievements\/|experience-and-accomplishments\.md).*$/gm, '')
      html = md.render(source, page)
      front.updated = dates.get(page.file)
      front.words = source.match(/\S+/g)?.length || 0
    } else html = directory(dir, list)
    if (!html.trim()) html = `<h1>${esc(page.text)}</h1><p>This note is currently empty.</p>`
    for (const file of dir.downloads || [])
      if (!i) html += `<p><a href="${base}files/${encodeURI(file)}">${esc(path.basename(file))}</a></p>`
    write(
      '.generated' + page.link + 'index.html',
      `<html lang="en"><head><title>${esc(page.text)}</title></head><body><span hidden data-pagefind-filter="domain">${esc(crumbs[0].text)}</span><span hidden data-pagefind-meta="trail">${esc(crumbs.map((c) => c.text).join(' / '))}</span><article class="note">${html}</article></body></html>`,
    )
    metadata.set(page.link, front)
  }
}
for (const [link, front] of metadata) {
  if (incoming.has(link)) front.references = [...incoming.get(link).values()]
  write('src' + link + 'index.md', `---\n${JSON.stringify(front)}\n---\n\n<NoteBody />\n`)
}
for (const [from, to, id] of anchors)
  if (!to.ids?.has(id)) {
    broken.add(`${from} -> ${to.link}#${id}`)
    const file = '.generated' + pages.get(from).link + 'index.html'
    const href = pages.get(from) === to ? '' : base + to.link.slice(1)
    write(
      file,
      fs
        .readFileSync(file, 'utf8')
        .replaceAll(`href="${href}#${esc(id)}"`, href ? `href="${href}"` : ''),
    )
  }
for (const file of assets) write('src/public/files/' + file, fs.readFileSync('../' + file))
write('src/public/mark.svg', fs.readFileSync('src/.vitepress/mark.svg'))
write('src/public/mermaid.min.js', fs.readFileSync('node_modules/mermaid/dist/mermaid.min.js'))
if (routes.size !== pages.size + [...dirs.values()].filter((d) => !d.hub).length)
  throw Error('Incomplete document coverage')
// Store each branch once; the explorer renders only expanded descendants.
function branch(dir) {
  return {
    ...item(dir),
    count: dir.count,
    children: [...dir.notes.map(item), ...dir.children.map(branch)],
  }
}
const tree = roots.map(branch)
const categories = roots.map((d) => ({ ...item(d), count: d.count }))
write('src/.vitepress/catalog.json', JSON.stringify({ categories, tree, total: pages.size }))
console.log(
  `${pages.size} notes, ${routes.size} routes, ${assets.size} assets, ${diagrams} diagrams, ${anchors.length} anchors, ${broken.size} unresolved links`,
)
for (const issue of broken) console.warn(issue)
