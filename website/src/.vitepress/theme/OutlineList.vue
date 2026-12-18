<script setup lang="ts">
import { useData } from 'vitepress'
import { computed, reactive, watch } from 'vue'
interface Heading {
  title: string
  link: string
  children?: Heading[]
}
const props = defineProps<{ headers: Heading[]; root?: boolean }>()
const { page } = useData()
const folded = reactive(new Set<string>())
watch(
  () => page.value.relativePath,
  () => folded.clear(),
)
// Flatten only for display. Keep hidden links mounted for VitePress scroll tracking.
const rows = computed(() => {
  function visit(items: Heading[], parents: string[]): { heading: Heading; parents: string[] }[] {
    return items.flatMap((heading) => [
      { heading, parents },
      ...visit(heading.children || [], [...parents, heading.link]),
    ])
  }
  return visit(props.headers, [])
})
const groups = computed(() => rows.value.filter((r) => r.heading.children?.length))
function toggle(link: string) {
  if (folded.has(link)) folded.delete(link)
  else folded.add(link)
}
function toggleAll() {
  if (folded.size) folded.clear()
  else for (const { heading } of groups.value) folded.add(heading.link)
}
</script>
<template>
  <button v-if="groups.length" class="fold-all" @click="toggleAll">
    {{ folded.size ? 'Expand all' : 'Collapse all' }}
  </button>
  <ul class="VPDocOutlineItem reader-outline">
    <li
      v-for="{ heading, parents } in rows"
      :key="heading.link"
      v-show="!parents.some((id) => folded.has(id))"
      :style="{ paddingLeft: parents.length * 10 + 'px' }"
    >
      <button
        v-if="heading.children?.length"
        :aria-expanded="!folded.has(heading.link)"
        :aria-label="`${folded.has(heading.link) ? 'Expand' : 'Collapse'} ${heading.title}`"
        @click="toggle(heading.link)"
      >
        <svg viewBox="0 0 16 16" width="14" aria-hidden="true">
          <path d="m6 3 5 5-5 5" fill="none" stroke="currentColor" stroke-width="1.6" />
        </svg>
      </button>
      <a class="outline-link" :href="heading.link">{{ heading.title }}</a>
    </li>
  </ul>
</template>
<style scoped>
.fold-all {
  font-size: 12px;
  font-weight: 600;
  padding: 3px 0 8px;
  color: var(--vp-c-brand-1);
}
.reader-outline li {
  display: flex;
  align-items: flex-start;
  font-size: 13px;
  line-height: 1.45;
  color: var(--vp-c-text-2);
  margin: 2px 0;
}
.reader-outline button {
  display: grid;
  place-items: center;
  width: 24px;
  height: 31px;
  flex: none;
  border-radius: 5px;
}
button[aria-expanded='true'] svg {
  transform: rotate(90deg);
}
.reader-outline a {
  flex: 1;
  padding: 6px 4px;
  border-radius: 5px;
  overflow-wrap: anywhere;
}
.reader-outline a:only-child {
  margin-left: 24px;
}
.reader-outline :is(a:hover, button:hover, a.active) {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
@media (max-width: 1279px) {
  .reader-outline button {
    width: 36px;
    height: 40px;
  }
  .reader-outline a {
    padding: 10px 4px;
  }
}
</style>
