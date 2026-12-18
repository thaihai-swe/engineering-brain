<script setup lang="ts">
import { withBase } from 'vitepress'
interface Entry {
  text: string
  link: string
  count?: number
  children?: Entry[]
}
defineProps<{ nodes: Entry[]; query: string; current: string; expanded: Set<string> }>()
const emit = defineEmits<{ toggle: [link: string] }>()
</script>

<template>
  <ul class="branches">
    <li v-for="node in nodes" :key="node.link">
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
          :aria-current="current === node.link ? 'page' : undefined"
        >
          <svg v-if="!node.children?.length" aria-hidden="true" viewBox="0 0 16 16">
            <path d="M3 1.5h6l4 4v9H3z M9 2v4h4 M6 9h4 M6 12h3" />
          </svg>
          <span v-if="query && node.text.toLowerCase().includes(query)"
            >{{ node.text.slice(0, node.text.toLowerCase().indexOf(query))
            }}<mark>{{
              node.text.slice(
                node.text.toLowerCase().indexOf(query),
                node.text.toLowerCase().indexOf(query) + query.length,
              )
            }}</mark
            >{{ node.text.slice(node.text.toLowerCase().indexOf(query) + query.length) }}</span
          ><span v-else>{{ node.text }}</span>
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
