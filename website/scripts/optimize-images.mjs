import fs from 'node:fs'
import path from 'node:path'
import sharp from 'sharp'

// Optimize copied raster assets in place so links and book HTML stay unchanged.
const roots = ['src/public/files', 'src/public/books-page']
const MAX_EDGE = 2400
const CONCURRENCY = 4

function walk(dir) {
  if (!fs.existsSync(dir)) return []
  return fs.readdirSync(dir, { withFileTypes: true }).flatMap((entry) => {
    const file = path.join(dir, entry.name)
    return entry.isDirectory() ? walk(file) : [file]
  })
}

async function optimize(file) {
  const ext = path.extname(file).toLowerCase()
  if (!['.png', '.jpg', '.jpeg'].includes(ext)) return 0
  const before = fs.statSync(file).size
  try {
    const meta = await sharp(file, { failOn: 'none' }).metadata()
    const needsResize = meta.width > MAX_EDGE || meta.height > MAX_EDGE
    // Leave small, already-sized images alone to keep builds fast.
    if (!needsResize && before < 120 * 1024) return 0
    const pipeline = sharp(file, { failOn: 'none' })
      .rotate()
      .resize({ width: MAX_EDGE, height: MAX_EDGE, fit: 'inside', withoutEnlargement: true })
    const buffer =
      ext === '.png'
        ? await pipeline.png({ compressionLevel: 9, palette: true, quality: 85, effort: 6 }).toBuffer()
        : await pipeline.jpeg({ quality: 82, mozjpeg: true }).toBuffer()
    if (buffer.length >= before) return 0
    fs.writeFileSync(file, buffer)
    return before - buffer.length
  } catch (error) {
    console.warn(`Skipped image ${file}: ${error.message}`)
    return 0
  }
}

const files = roots.flatMap(walk)
let index = 0
let saved = 0
let optimized = 0
async function worker() {
  while (index < files.length) {
    const file = files[index++]
    const delta = await optimize(file)
    if (delta > 0) {
      saved += delta
      optimized++
    }
  }
}
await Promise.all(Array.from({ length: CONCURRENCY }, worker))
console.log(
  `Optimized ${optimized} images, saved ${(saved / 1048576).toFixed(1)} MB`,
)
