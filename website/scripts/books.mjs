import fs from 'node:fs'
import path from 'node:path'

// Trusted HTML decks are standalone pages, never Markdown or Vue templates.
export function publishBooks(eligible, write) {
  const files = new Set(
    eligible.filter(
      (f) =>
        f.startsWith('books-page/') &&
        /\.(?:html?|css|js|png|jpe?g|gif|svg|webp|avif|woff2?|ttf|mp3|mp4)$/i.test(f),
    ),
  )
  const groups = new Map()
  const illustrations = new Map()
  const publicLink = (file) => '/' + file.split('/').map(encodeURIComponent).join('/')
  const missing = new Set()
  const compare = new Intl.Collator('vi', { numeric: true, sensitivity: 'base' }).compare
  let total = 0
  for (const file of [...files].sort(compare)) {
    const target = 'src/public/' + file
    if (!/\.html?$/i.test(file)) {
      write(target, fs.readFileSync('../' + file))
      continue
    }
    const folder = path.dirname(file)
    const book = path.relative('books-page', folder) || 'Standalone pages'
    if (!groups.has(book)) groups.set(book, [])
    const html = fs.readFileSync('../' + file, 'utf8')
    const title =
      html
        .match(/<title\b[^>]*>([\s\S]*?)<\/title>/i)?.[1]
        .replace(/\s+/g, ' ')
        .trim() || path.basename(file)
    const link = publicLink(file)
    groups.get(book).push({ title, link })
    total++
    // Some decks use common.js and common.css in the book folder, others use ../.
    for (const name of ['common.css', 'common.js']) {
      const shared = 'books-page/' + name
      const local = path.join(folder, name)
      if (
        !files.has(local) &&
        files.has(shared) &&
        (html.includes(`"${name}"`) || html.includes(`'${name}'`))
      ) {
        write('src/public/' + local, fs.readFileSync('../' + shared))
        files.add(local)
      }
    }
    // Avoid broken image icons and 404s when an illustration wasn't supplied.
    const output = html.replace(/<img\b[^>]*?\ssrc=["']([^"']+)["'][^>]*>/gi, (tag, src) => {
      if (/^(?:[a-z]+:|\/|#)/i.test(src)) return tag
      const image = path.join(folder, decodeURI(src.split(/[?#]/)[0]))
      if (files.has(image)) {
        if (
          image.startsWith(folder + '/') &&
          /\.(?:png|jpe?g|webp|avif)$/i.test(image) &&
          !illustrations.has(folder)
        )
          illustrations.set(folder, image)
        return tag
      }
      missing.add(image)
      return tag.replace(/\ssrc=["'][^"']+["']/i, ' hidden')
    })
    write(target, output)
  }
  const books = [...groups].map(([name, pages]) => {
    const folder = path.join('books-page', name === 'Standalone pages' ? '' : name)
    const cover =
      [...files].find(
        (file) =>
          [folder, path.join(folder, 'images'), path.join(folder, 'assets')].includes(
            path.dirname(file),
          ) && /^cover\.(?:png|jpe?g|webp|avif)$/i.test(path.basename(file)),
      ) || illustrations.get(folder)
    return { name: name.trim(), pages, cover: cover ? publicLink(cover) : null }
  })
  write('src/.vitepress/books.json', JSON.stringify({ books, total }))
  console.log(
    `${total} standalone HTML pages across ${books.length} book folders; ${missing.size} unavailable illustrations`,
  )
  for (const file of missing) console.warn('Missing book image:', file)
}
