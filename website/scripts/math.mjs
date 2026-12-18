// Some imported TeX contains literal control bytes from string escape sequences.
// Retry only failed math tokens, never prose, examples or valid expressions.
function recover(source) {
  if (source.trimEnd().endsWith('}}') && source.split('}').length === source.split('{').length + 1) {
    source = source.trimEnd().slice(0, -1)
  }
  return source
    .replace(/\x07/g, '\\a')
    .replace(/\x08/g, '\\b')
    .replace(/\x0b/g, '\\v')
    .replace(/\x0c/g, '\\f')
    .replace(/\n(?=angle|ho|ight|floor|ceil)/g, '\\r')
    .replace(/\t(?=[a-z])/g, '\\t')
    .replace(/\\bbox\[[^\]]*\]/g, '\\boxed')
    .replaceAll('\\centernot\\to', '\\nrightarrow')
    .replaceAll('r@{\\quad}l', 'rl')
    .replaceAll('\\\\$', '\\$')
    .replace(/(?<!\\)#/g, '\\#')
    .replace(/\\text\{([^{}]*)\\mathbin\{\\Vert\}([^{}]*)\}/g, '\\text{$1}\\mathbin{\\Vert}\\text{$2}')
    .replace(
      /\\(text(?:tt)?)\{([^{}]+)\}/g,
      (_, name, text) =>
        `\\${name}{${text
          .replaceAll('^', '\\textasciicircum{}')
          .replace(/(?<!\\)([_&$%])/g, '\\$1')
          .replace(/\\(min|max)/g, '$1')}}`,
    )
}
export function mathFallback(md) {
  for (const name of ['math_inline', 'math_block']) {
    const render = md.renderer.rules[name]
    md.renderer.rules[name] = (tokens, i, ...args) => {
      const original = render(tokens, i, ...args)
      if (!original.includes('class="katex-error"')) return original
      const token = tokens[i]
      const retry = render([{ ...token, content: recover(token.content) }], 0, ...args)
      return retry.includes('class="katex-error"')
        ? `<code class="tex-source">${md.utils.escapeHtml(token.content)}</code>`
        : retry
    }
  }
}
