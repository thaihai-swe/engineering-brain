// Only used after Mermaid rejects the verbatim diagram. Escape punctuation in
// messages, legacy async arrows, multi-word subgraph IDs and edge labels.
export function normalize(source) {
  if (/^\s*sequenceDiagram/.test(source)) {
    return source.replace(/->\)/g, '-)').replace(/;(?=\s+\S)/g, '#59;')
  }
  for (const [, name] of source.matchAll(/^\s*subgraph ([\w-]+(?: [\w-]+)+)$/gm)) {
    const id = name.replaceAll(' ', '_')
    source = source.replaceAll(name, id).replace(`subgraph ${id}`, `subgraph ${id}["${name}"]`)
  }
  return source.replace(/\|([^|"\n]*[()<>][^|"\n]*)\|/g, '|"$1"|')
}
