import { button, copyText as copy, download, viewer, zoomMedia } from './media'
function toolBar(block: HTMLElement) {
  const bar = document.createElement('div')
  bar.className = 'block-tools'
  block.before(bar)
  const fullscreen = button('Fullscreen', () => {
    const { modal, bar: actions, view } = viewer('Fullscreen content')
    const container = document.createElement('div')
    container.className = 'vp-doc note enlarged'
    view.append(container)
    const placeholder = document.createComment('content')
    bar.before(placeholder)
    container.append(bar, block)
    fullscreen.hidden = true
    actions.classList.add('content-actions')
    modal.addEventListener('close', () => {
      placeholder.replaceWith(bar, block)
      fullscreen.hidden = false
      fullscreen.focus()
    })
    modal.showModal()
  })
  bar.append(fullscreen)
  return bar
}
function codeTools(block: HTMLElement) {
  const code = block.querySelector('code')!,
    pre = block.querySelector('pre')!
  const text = code.textContent || '',
    lang = block.querySelector('.lang')?.textContent || 'text'
  const extensions: Record<string, string> = {
    csharp: 'cs',
    javascript: 'js',
    typescript: 'ts',
    python: 'py',
    bash: 'sh',
    text: 'txt',
  }
  const bar = toolBar(block)
  bar.classList.add('code-tools')
  const title = block.dataset.title
  const name = document.createElement('strong')
  name.textContent = title || lang
  if (title) {
    const badge = document.createElement('span')
    badge.className = 'code-lang'
    badge.textContent = lang
    name.append(badge)
  }
  const lines = button('Lines', () => {
    let numbers = pre.querySelector('.numbers')
    if (!numbers) {
      numbers = document.createElement('span')
      numbers.className = 'numbers vp-copy-ignore'
      numbers.setAttribute('aria-hidden', 'true')
      numbers.textContent = text
        .trimEnd()
        .split('\n')
        .map((_, i) => i + 1)
        .join('\n')
      pre.prepend(numbers)
    }
    lines.setAttribute('aria-pressed', String(pre.classList.toggle('numbered')))
    pre.classList.remove('wrapped')
    wrap.setAttribute('aria-pressed', 'false')
  })
  const wrap = button('Wrap', () => {
    wrap.setAttribute('aria-pressed', String(pre.classList.toggle('wrapped')))
    pre.classList.remove('numbered')
    lines.setAttribute('aria-pressed', 'false')
  })
  lines.setAttribute('aria-pressed', 'false')
  wrap.setAttribute('aria-pressed', 'false')
  const copyCode = button('Copy', () => copy(copyCode, text))
  bar.prepend(name, lines, wrap)
  if (text.split('\n').length > 35) {
    const fold = button('Collapse', () => {
      fold.textContent = pre.classList.toggle('short') ? 'Expand' : 'Collapse'
    })
    bar.prepend(fold)
  }
  bar.append(
    button('Download', () =>
      download(
        new Blob([text], { type: 'text/plain' }),
        'example.' + (extensions[lang] || lang.replace(/[^a-z0-9]/gi, '') || 'txt'),
      ),
    ),
    copyCode,
  )
  block.classList.add('enhanced')
  requestAnimationFrame(() => {
    if (block.getBoundingClientRect().height > 520) bar.classList.add('is-sticky')
  })
}
function tableTools(table: HTMLTableElement) {
  const scroll = document.createElement('div')
  scroll.className = 'table-scroll'
  scroll.tabIndex = 0
  scroll.setAttribute('role', 'region')
  scroll.setAttribute('aria-label', table.caption?.textContent?.trim() || 'Scrollable table')
  table.before(scroll)
  scroll.append(table)
  const bar = toolBar(scroll)
  const pin = button('Pin column', () =>
    pin.setAttribute('aria-pressed', String(table.classList.toggle('pinned'))),
  )
  const markdown = button('Copy Markdown', () => {
    const rows = Array.from(table.rows, (row) =>
      Array.from(row.cells, (c) => c.innerText.replaceAll('|', '\\|').replaceAll('\n', '<br>')),
    )
    if (rows.length)
      rows.splice(
        1,
        0,
        rows[0].map(() => '---'),
      )
    copy(markdown, rows.map((row) => '| ' + row.join(' | ') + ' |').join('\n'))
  })
  bar.append(
    pin,
    markdown,
    button('CSV', () => {
      const csv = Array.from(table.rows, (row) =>
        Array.from(
          row.cells,
          (c) => `"${c.innerText.replace(/^([\s]*[=+@-])/, "'$1").replaceAll('"', '""')}"`,
        ).join(','),
      ).join('\r\n')
      download(new Blob([csv], { type: 'text/csv' }), 'table.csv')
    }),
  )
}
export function enhance(note: HTMLElement) {
  note.querySelectorAll<HTMLElement>('.language-code').forEach(codeTools)
  note.querySelectorAll<HTMLTableElement>('table').forEach(tableTools)
  for (const img of note.querySelectorAll<HTMLImageElement>('img[src]')) {
    if (img.closest('a')) continue
    img.loading ||= 'lazy'
    img.decoding = 'async'
    const anchor = img.parentElement?.tagName === 'P' ? img.parentElement : null
    const standalone =
      !!anchor &&
      anchor.children.length === 1 &&
      Array.from(anchor.childNodes).every(
        (node) => node === img || (node.nodeType === Node.TEXT_NODE && !node.textContent?.trim()),
      )
    const figure = document.createElement('figure')
    figure.className = 'media-figure'
    const b = button('', () => zoomMedia(img))
    b.className = 'zoom-image'
    b.setAttribute('aria-label', 'Enlarge ' + (img.alt || 'image'))
    const marker = standalone ? null : document.createComment('')
    if (marker) img.before(marker)
    figure.append(b)
    b.append(img)
    if (standalone) anchor!.replaceWith(figure)
    else marker!.replaceWith(figure)
    const captionText = (img.title || img.alt || '').trim()
    if (captionText && !/\.(png|jpe?g|svg|gif|webp|avif)$/i.test(captionText)) {
      const caption = document.createElement('figcaption')
      caption.textContent = captionText
      figure.append(caption)
    }
  }
  for (const a of note.querySelectorAll<HTMLAnchorElement>('a.header-anchor')) {
    const b = button('Copy link', () => copy(b, a.href))
    b.className = 'section-copy ignore-header'
    a.parentElement?.append(b)
  }
}
