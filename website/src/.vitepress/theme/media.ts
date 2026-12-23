export function button(label: string, action: () => void) {
  const b = document.createElement('button')
  b.type = 'button'
  b.textContent = label
  b.onclick = action
  return b
}
const copyTimers = new WeakMap<HTMLButtonElement, ReturnType<typeof setTimeout>>()
export async function copyText(
  b: HTMLButtonElement,
  text: string,
  success = 'Copied',
  failure = 'Copy unavailable',
) {
  const before = b.textContent
  clearTimeout(copyTimers.get(b))
  b.setAttribute('aria-live', 'polite')
  try {
    await navigator.clipboard.writeText(text)
    b.textContent = success
    b.classList.add('copied')
  } catch {
    b.textContent = failure
    b.classList.add('copy-failed')
  }
  copyTimers.set(
    b,
    setTimeout(() => {
      b.textContent = before
      b.classList.remove('copied', 'copy-failed')
    }, 1600),
  )
}
export function download(data: Blob, name: string) {
  const a = document.createElement('a')
  a.href = URL.createObjectURL(data)
  a.download = name
  a.click()
  setTimeout(() => URL.revokeObjectURL(a.href), 30000)
}
export function viewer(title: string) {
  const modal = document.createElement('dialog')
  modal.className = 'expanded'
  modal.setAttribute('aria-label', title)
  const view = document.createElement('div'),
    bar = document.createElement('div')
  bar.append(button('Close', () => modal.close()))
  modal.append(bar, view)
  document.body.append(modal)
  modal.addEventListener('close', () => modal.remove())
  return { modal, bar, view }
}
function serialize(svg: SVGSVGElement) {
  const clone = svg.cloneNode(true) as SVGSVGElement
  const { width, height } = svg.viewBox.baseVal
  clone.style.removeProperty('max-width')
  clone.style.removeProperty('width')
  clone.style.removeProperty('height')
  clone.setAttribute('width', String(width || svg.clientWidth))
  clone.setAttribute('height', String(height || svg.clientHeight))
  return new XMLSerializer().serializeToString(clone)
}
async function savePNG(svg: SVGSVGElement) {
  const image = new Image()
  image.src = 'data:image/svg+xml;charset=utf-8,' + encodeURIComponent(serialize(svg))
  await image.decode()
  const canvas = document.createElement('canvas')
  // Limit memory on very large diagrams, especially on mobile browsers.
  const scale = Math.min(2, 4096 / Math.max(image.naturalWidth, image.naturalHeight))
  canvas.width = Math.max(1, Math.round(image.naturalWidth * scale))
  canvas.height = Math.max(1, Math.round(image.naturalHeight * scale))
  const ctx = canvas.getContext('2d')!
  ctx.fillStyle = document.documentElement.classList.contains('dark') ? '#16181d' : '#fff'
  ctx.fillRect(0, 0, canvas.width, canvas.height)
  ctx.drawImage(image, 0, 0, canvas.width, canvas.height)
  const blob = await new Promise<Blob | null>((resolve) => canvas.toBlob(resolve))
  if (!blob) throw Error('Could not export diagram')
  download(blob, 'diagram.png')
}
export function zoomMedia(source: SVGSVGElement | HTMLImageElement) {
  const image = source instanceof HTMLImageElement
  const { modal, bar, view } = viewer(image ? 'Fullscreen image' : 'Fullscreen diagram')
  const media = source.cloneNode(true) as HTMLImageElement | SVGSVGElement
  if (media instanceof HTMLImageElement) {
    media.loading = 'eager'
    media.alt = source.getAttribute('alt') || 'Image'
  }
  view.append(media)
  view.className = 'zoom-view'
  view.tabIndex = 0
  view.setAttribute(
    'aria-label',
    'Zoomable media. Use plus and minus keys to zoom, 0 to fit, and arrow keys to pan.',
  )
  let scale = 1
  const status = document.createElement('output')
  status.setAttribute('aria-live', 'polite')
  function zoom(value: number, x = view.clientWidth / 2, y = view.clientHeight / 2) {
    const next = Math.max(0.001, Math.min(16, value))
    const ratio = next / scale
    const left = (view.scrollLeft + x) * ratio - x,
      top = (view.scrollTop + y) * ratio - y
    media.style.width = `${next * 100}%`
    status.textContent = Math.round(next * 100) + '%'
    scale = next
    view.scrollTo(left, top)
  }
  function fit(mode: 'width' | 'height' | 'both' = 'both') {
    const bounds = media.getBoundingClientRect()
    const heightScale = bounds.height ? (scale * view.clientHeight) / bounds.height : 1
    zoom(mode === 'width' ? 1 : mode === 'height' ? heightScale : Math.min(1, heightScale))
    view.scrollTo(0, 0)
  }
  bar.prepend(
    button('Zoom out', () => zoom(scale / 1.25)),
    status,
    button('Zoom in', () => zoom(scale * 1.25)),
    button('Fit', () => fit()),
    button('Fit width', () => fit('width')),
    button('Fit height', () => fit('height')),
  )
  const add = (b: HTMLButtonElement) => bar.insertBefore(b, bar.lastChild)
  if (image) {
    add(
      button('Download', () => {
        const a = document.createElement('a')
        a.href = source.src
        a.download = ''
        a.click()
      }),
    )
  } else {
    add(
      button('SVG', () =>
        download(new Blob([serialize(source)], { type: 'image/svg+xml' }), 'diagram.svg'),
      ),
    )
    const png = button('PNG', async () => {
      png.disabled = true
      try {
        await savePNG(source)
      } catch {
        status.textContent = 'PNG unavailable. Try SVG.'
      } finally {
        png.disabled = false
      }
    })
    add(png)
  }
  view.addEventListener('keydown', (e) => {
    if (e.key === '+' || e.key === '=') {
      zoom(scale * 1.25)
      e.preventDefault()
    } else if (e.key === '-') {
      zoom(scale / 1.25)
      e.preventDefault()
    } else if (e.key === '0') {
      fit()
      e.preventDefault()
    } else if (e.key.startsWith('Arrow')) {
      const step = 60
      view.scrollBy({
        left: e.key === 'ArrowLeft' ? -step : e.key === 'ArrowRight' ? step : 0,
        top: e.key === 'ArrowUp' ? -step : e.key === 'ArrowDown' ? step : 0,
      })
      e.preventDefault()
    }
  })
  view.ondblclick = () => fit()
  view.onwheel = (e) => {
    e.preventDefault()
    zoom(scale * Math.exp(-e.deltaY * 0.002), e.clientX, e.clientY - view.getBoundingClientRect().top)
  }
  const points = new Map<number, PointerEvent>()
  function distance() {
    const [a, b] = [...points.values()]
    return Math.hypot(a.clientX - b.clientX, a.clientY - b.clientY)
  }
  view.onpointerdown = (e) => {
    view.setPointerCapture(e.pointerId)
    points.set(e.pointerId, e)
  }
  view.onpointermove = (e) => {
    const old = points.get(e.pointerId)
    if (!old) return
    const d = points.size === 2 ? distance() : 0
    points.set(e.pointerId, e)
    if (d) zoom((scale * distance()) / d)
    else view.scrollBy(old.clientX - e.clientX, old.clientY - e.clientY)
  }
  view.onlostpointercapture = (e) => points.delete(e.pointerId)
  media.style.width = '100%'
  modal.showModal()
  if (media instanceof HTMLImageElement && !media.complete) media.onload = () => fit()
  else fit()
}
