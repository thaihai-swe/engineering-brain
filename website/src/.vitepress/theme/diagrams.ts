import { normalize } from './normalize.mjs'
import { withBase } from 'vitepress'

type Mermaid = typeof import('mermaid').default
let engine: Promise<Mermaid> | undefined
let serial = 0
function load() {
  return (engine ??= new Promise((resolve, reject) => {
    const script = document.createElement('script')
    script.src = withBase('/mermaid.min.js')
    script.onload = () => {
      const api = (window as any).mermaid as Mermaid
      api.initialize({
        startOnLoad: false,
        securityLevel: 'strict',
        theme: 'neutral',
        suppressErrorRendering: true,
      })
      resolve(api)
    }
    script.onerror = reject
    document.head.append(script)
  }))
}
function button(label: string, action: () => void) {
  const b = document.createElement('button')
  b.textContent = label
  b.onclick = action
  return b
}
function expand(figure: Element) {
  const modal = document.createElement('dialog')
  modal.className = 'expanded'
  modal.setAttribute('aria-label', 'Fullscreen diagram')
  const view = document.createElement('div')
  const bar = document.createElement('div')
  const svg = figure.querySelector('svg')!
  const fit = () => (svg.style.width = '100%')
  function zoom(factor: number) {
    svg.style.width = Math.max(25, Math.min(800, parseFloat(svg.style.width) * factor)) + '%'
  }
  fit()
  view.append(svg)
  bar.append(
    button('Zoom out', () => zoom(0.8)),
    button('Fit', fit),
    button('Zoom in', () => zoom(1.25)),
    button('Close', () => modal.close()),
  )
  modal.append(bar, view)
  document.body.append(modal)
  modal.onclose = () => {
    fit()
    figure.append(svg)
    modal.remove()
  }
  modal.showModal()
}
export function observeDiagrams(note: HTMLElement) {
  const observer = new IntersectionObserver(
    (entries) => {
      for (const entry of entries)
        if (entry.isIntersecting) {
          observer.unobserve(entry.target)
          render(entry.target)
        }
    },
    { rootMargin: '300px' },
  )
  async function render(figure: Element) {
    const source = figure.textContent || ''
    try {
      const api = await load()
      if (!figure.isConnected) return
      const valid = await api.parse(source, { suppressErrors: true })
      const { svg } = await api.render('diagram' + serial++, valid ? source : normalize(source))
      figure.innerHTML = svg
      figure.prepend(button('Fullscreen ↗', () => expand(figure)))
    } catch {
      figure.prepend('Diagram unavailable — showing source.')
    }
  }
  note.querySelectorAll('.diagram').forEach((el) => observer.observe(el))
  return () => observer.disconnect()
}
