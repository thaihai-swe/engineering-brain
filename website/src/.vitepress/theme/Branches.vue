<script setup lang="ts">
import { withBase } from 'vitepress'
import { computed } from 'vue'
interface Entry {
  text: string
  link: string
  count?: number
  children?: Entry[]
}
const props = defineProps<{ nodes: Entry[]; query: string; current: string; expanded: Set<string> }>()
const emit = defineEmits<{ toggle: [link: string] }>()
// Keep original names for filtering and accessible labels. Route segments retain zero padding.
const rows = computed(() =>
  props.nodes.map((node) => {
    const sequence = node.link.match(/\/(day|lesson|guide)-(\d+(?:-\d+)?)(?:-[a-z].*)?\/$/i)
    const badge = !node.children && !props.query && sequence ? sequence[2].replace('-', '.') : ''
    const title = badge
      ? node.text.replace(/^.{0,28}?\b(?:day|lesson|guide)\s*\d+(?:[.-]\d+)?\s*[:—–-]\s*/iu, '') ||
        node.text
      : node.text
    return { node, badge, title, match: props.query ? title.toLowerCase().indexOf(props.query) : -1 }
  }),
)
</script>

<template>
  <ul class="branches">
    <li v-for="{ node, title, badge, match } in rows" :key="node.link">
      <div
        class="tree-row"
        :class="{ ancestor: current.startsWith(node.link), selected: current === node.link }"
      >
        <button
          v-if="node.children?.length"
          :aria-expanded="expanded.has(node.link)"
          :aria-label="`${expanded.has(node.link) ? 'Collapse' : 'Expand'} ${node.text}`"
          @click="emit('toggle', node.link)"
        >
          <svg aria-hidden="true" viewBox="0 0 16 16"><path d="m6 3 5 5-5 5" /></svg>
        </button>
        <a
          :href="withBase(node.link)"
          :title="node.text"
          :aria-label="node.text"
          :aria-current="current === node.link ? 'page' : undefined"
        >
          <b v-if="badge" class="sequence" aria-hidden="true">{{ badge }}</b>
          <svg v-else-if="!node.children?.length" aria-hidden="true" viewBox="0 0 16 16">
            <path d="M3 1.5h6l4 4v9H3z M9 2v4h4 M6 9h4 M6 12h3" />
          </svg>
          <span v-if="match >= 0"
            >{{ title.slice(0, match) }}<mark>{{ title.slice(match, match + query.length) }}</mark
            >{{ title.slice(match + query.length) }}</span
          >
          <span v-else>{{ title }}</span>
          <small v-if="node.count" :aria-label="`${node.count} documents`">{{ node.count }}</small>
        </a>
      </div>
      <Branches
        v-if="node.children?.length && expanded.has(node.link)"
        :nodes="node.children"
        :query="query"
        :current="current"
        :expanded="expanded"
        @toggle="emit('toggle', $event)"
      />
    </li>
  </ul>
</template>
