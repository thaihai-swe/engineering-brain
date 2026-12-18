import { reactive, watch } from 'vue'

export interface Entry {
  text: string
  link: string
  children?: Entry[]
  count?: number
}
export interface Position {
  id: string
  offset: number
  fraction: number
}
const defaults = () => ({
  width: 0,
  folders: [] as string[],
  searches: [] as string[],
  positions: {} as Record<string, Position>,
  list: false,
  compactTree: false,
  bookList: false,
  byCount: false,
  depth: 6,
  paper: false,
})
const key = 'engineering-brain:workspace'
export const workspace = reactive(defaults())
export function restore(raw: string) {
  const data = JSON.parse(raw)
  const clean = defaults()
  for (const k of ['folders', 'searches'] as const)
    if (Array.isArray(data[k])) clean[k] = data[k].filter((s: unknown) => typeof s === 'string')
  if (Number.isInteger(data.width) && data.width >= 220 && data.width <= 520) clean.width = data.width
  if ([2, 3, 4, 6].includes(data.depth)) clean.depth = data.depth
  for (const k of ['list', 'byCount', 'paper', 'compactTree', 'bookList'] as const)
    clean[k] = data[k] === true
  for (const [path, pos] of Object.entries<Position>(data.positions || {})) {
    if (
      path.startsWith('/docs/') &&
      typeof pos.id === 'string' &&
      Number.isFinite(pos.offset) &&
      Number.isFinite(pos.fraction)
    )
      clean.positions[path] = pos
  }
  Object.assign(workspace, clean)
}
let started = false
export function initialize() {
  if (started) return
  started = true
  try {
    restore(localStorage.getItem(key) || '{}')
  } catch {}
  watch(
    workspace,
    () => {
      try {
        localStorage.setItem(key, JSON.stringify(workspace))
      } catch {}
    },
    { deep: true, immediate: true },
  )
}
export function flatten(tree: Entry[]): Entry[] {
  return tree.flatMap((e) => [e, ...flatten(e.children || [])])
}
export function remember(list: string[], value: string, limit = 15) {
  return [value, ...list.filter((v) => v !== value)].slice(0, limit)
}
