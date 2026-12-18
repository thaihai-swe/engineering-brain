import { button, zoomMedia } from './media'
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
    const pre = figure.querySelector('pre')!
    const source = pre.textContent || ''
    const toolbar = document.createElement('div')
    toolbar.className = 'diagram-tools'
    const copy = button('Copy source', async () => {
      try {
        await navigator.clipboard.writeText(source)
        copy.textContent = 'Copied'
      } catch {
        copy.textContent = 'Select source instead'
      }
      setTimeout(() => (copy.textContent = 'Copy source'), 1800)
    })
    toolbar.append(copy)
    figure.prepend(toolbar)
    try {
      const api = await load()
      if (!figure.isConnected) return
      const valid = await api.parse(source, { suppressErrors: true })
      const { svg } = await api.render('diagram' + serial++, valid ? source : normalize(source))
      const rendered = document.createElement('div')
      rendered.className = 'diagram-content'
      rendered.innerHTML = svg
      const graphic = rendered.querySelector('svg')
      if (!graphic) throw Error('No SVG')
      figure.append(rendered)
      const diagram = button('Diagram', () => select(false))
      const raw = button('Source', () => select(true))
      const full = button('Fullscreen ↗', () => zoomMedia(graphic!))
      function select(showSource: boolean) {
        diagram.setAttribute('aria-pressed', String(!showSource))
        raw.setAttribute('aria-pressed', String(showSource))
        rendered.hidden = showSource
        pre.hidden = !showSource
        full.hidden = showSource
      }
      toolbar.prepend(diagram, raw)
      toolbar.append(full)
      select(false)
    } catch {
      figure.prepend('Diagram unavailable — showing source.')
    }
  }
  note.querySelectorAll('.diagram').forEach((el) => observer.observe(el))
  return () => observer.disconnect()
}
