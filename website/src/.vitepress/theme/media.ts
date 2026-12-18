export function button(label: string, action: () => void) {
  const b = document.createElement('button')
  b.type = 'button'
  b.textContent = label
  b.onclick = action
  return b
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
  let scale = 1
  const status = document.createElement('output')
  function zoom(value: number, x = view.clientWidth / 2, y = view.clientHeight / 2) {
    const next = Math.max(0.25, Math.min(8, value))
    const ratio = next / scale
    const left = (view.scrollLeft + x) * ratio - x,
      top = (view.scrollTop + y) * ratio - y
    media.style.width = `${next * 100}%`
    status.textContent = Math.round(next * 100) + '%'
    scale = next
    view.scrollTo(left, top)
  }
  const fit = () => {
    zoom(1)
    view.scrollTo(0, 0)
  }
  bar.prepend(
    button('Zoom out', () => zoom(scale / 1.25)),
    status,
    button('Fit', fit),
    button('Zoom in', () => zoom(scale * 1.25)),
    button('Download', () => {
      if (image) {
        const a = document.createElement('a')
        a.href = source.src
        a.download = ''
        a.click()
      } else
        download(
          new Blob([new XMLSerializer().serializeToString(source)], { type: 'image/svg+xml' }),
          'diagram.svg',
        )
    }),
  )
  view.ondblclick = fit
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
  modal.showModal()
  fit()
}
