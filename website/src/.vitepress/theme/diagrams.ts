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
    const source = figure.textContent || ''
    try {
      const api = await load()
      if (!figure.isConnected) return
      const valid = await api.parse(source, { suppressErrors: true })
      const { svg } = await api.render('diagram' + serial++, valid ? source : normalize(source))
      figure.innerHTML = svg
      figure.prepend(button('Fullscreen ↗', () => zoomMedia(figure.querySelector('svg')!)))
    } catch {
      figure.prepend('Diagram unavailable — showing source.')
    }
  }
  note.querySelectorAll('.diagram').forEach((el) => observer.observe(el))
  return () => observer.disconnect()
}
