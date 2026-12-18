import fs from 'node:fs'
import path from 'node:path'

const root = 'src/.vitepress/dist'
const base = process.env.SITE_BASE || '/Learning-Notebooks/'
const routes = fs.readdirSync('.generated', { recursive: true }).filter((f) => f.endsWith('/index.html'))
const ids = new Map()
const fragments = []
const problems = new Set()
let count = 0
const { books, total } = JSON.parse(fs.readFileSync('src/.vitepress/books.json', 'utf8'))
const bookFiles = books.flatMap((book) =>
  book.pages.map((page) => decodeURIComponent(page.link.slice(1))),
)
const library = fs.readFileSync(path.join(root, 'books/index.html'), 'utf8')
if ((library.match(/target="_blank"[^>]*href="[^"]*books-page\//g) || []).length !== total)
  throw Error('Missing standalone book links')
console.log(`Checking ${total} standalone HTML pages`)
for (const file of ['index.html', 'books/index.html', ...bookFiles, ...routes]) {
  const html = fs.readFileSync(path.join(root, file), 'utf8')
  if (file.startsWith('docs/') && !html.includes('<article class="note">'))
    throw Error(`Missing note: ${file}`)
  ids.set(file, new Set(Array.from(html.matchAll(/\sid="([^"]+)"/g), (m) => m[1])))
  // Standalone slides can contain escaped HTML examples, not actual resource tags.
  const markup = file.startsWith('books-page/') ? (html.match(/<[a-z][^>]*>/gi) || []).join(' ') : html
  for (const [, href] of markup.matchAll(/\s(?:href|src)=["']([^"']+)["']/gi)) {
    if (/^(?:[a-z]+:|\/\/)/i.test(href)) continue
    const url = new URL(href.replaceAll('&amp;', '&'), 'https://example.org' + base + file)
    const target =
      decodeURIComponent(url.pathname.slice(base.length)).replace(/\/$/, '/index.html') || 'index.html'
    if (!url.pathname.startsWith(base) || !fs.existsSync(path.join(root, target)))
      problems.add(`${file} -> ${href}`)
    if (url.hash && target.endsWith('.html'))
      fragments.push([file, target, decodeURIComponent(url.hash.slice(1))])
    count++
  }
}
for (const [file, target, id] of fragments)
  if (!ids.get(target)?.has(id)) problems.add(`${file} -> ${target}#${id}`)
console.log(`Verified ${routes.length} routes and ${count} local references; ${problems.size} broken.`)
if (problems.size) {
  console.error([...problems].slice(0, 20))
  process.exitCode = 1
}
