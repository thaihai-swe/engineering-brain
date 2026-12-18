<script setup lang="ts">
import { computed, ref, watch, nextTick } from 'vue'
import { useData, withBase } from 'vitepress'
import type { Entry } from './workspace'
const { theme, frontmatter, page } = useData()
const menu = ref<HTMLElement>()
const active = ref<Entry>()
const current = computed(() => '/' + page.value.relativePath.replace(/index\.md$/, ''))
const path = computed(() => {
  const library: Entry = { text: 'Library', link: '/#library', children: theme.value.tree }
  const result = [library]
  for (const crumb of frontmatter.value.crumbs || []) {
    const folder = result.at(-1)?.children?.find((node) => node.link === crumb.link)
    if (folder) result.push(folder)
  }
  return result
})
function close() {
  menu.value?.hidePopover()
  active.value = undefined
}
watch(current, close)
async function show(e: MouseEvent, folder: Entry) {
  const popup = menu.value!
  if (active.value === folder && popup.matches(':popover-open')) return close()
  const rect = (e.currentTarget as HTMLElement).getBoundingClientRect()
  active.value = folder
  await nextTick()
  popup.showPopover()
  popup.style.left = Math.max(12, Math.min(rect.left, innerWidth - popup.offsetWidth - 12)) + 'px'
  popup.style.top = Math.max(12, Math.min(rect.bottom + 6, innerHeight - popup.offsetHeight - 12)) + 'px'
  const selected = popup.querySelector<HTMLElement>('[aria-current],.in-path')
  selected?.scrollIntoView({ block: 'nearest' })
  ;(selected || popup.querySelector('a'))?.focus({ preventScroll: true })
}
</script>
<template>
  <nav class="crumbs" aria-label="Breadcrumb">
    <div v-for="folder in path" :key="folder.link" class="crumb">
      <a :href="withBase(folder.link)">{{ folder.text }}</a>
      <button
        v-if="folder.children?.length"
        :aria-label="`Browse ${folder.text}`"
        :aria-expanded="active === folder"
        aria-controls="crumb-menu"
        @click="show($event, folder)"
      >
        <svg width="14" height="14" viewBox="0 0 16 16" aria-hidden="true">
          <path d="m4 6 4 4 4-4" fill="none" stroke="currentColor" stroke-width="1.7" />
        </svg>
      </button>
    </div>
    <div
      id="crumb-menu"
      popover
      ref="menu"
      @toggle="!menu?.matches(':popover-open') && (active = undefined)"
    >
      <a
        v-for="entry in active?.children"
        :key="entry.link"
        :href="withBase(entry.link)"
        :aria-current="entry.link === current ? 'page' : undefined"
        :class="{ 'in-path': current.startsWith(entry.link) }"
        @click="close"
        >{{ entry.text }}</a
      >
    </div>
  </nav>
</template>
<style scoped>
.crumb {
  display: flex;
  align-items: center;
  max-width: 100%;
  overflow-wrap: anywhere;
}
.crumb + .crumb:before {
  content: '/';
  color: var(--vp-c-text-3);
  margin: 0 8px;
}
.crumb button {
  padding: 6px;
  border-radius: 5px;
}
.crumb button:hover,
.crumb button[aria-expanded='true'],
#crumb-menu a:is(:hover, :focus, .in-path) {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
#crumb-menu {
  position: fixed;
  inset: auto;
  margin: 0;
  width: min(330px, calc(100vw - 24px));
  max-height: min(360px, 55dvh);
  background: var(--vp-c-bg);
  color: var(--vp-c-text-1);
  border: 1px solid var(--vp-c-divider);
  border-radius: 12px;
  box-shadow: var(--vp-shadow-3);
  padding: 6px;
  overflow: auto;
}
#crumb-menu a {
  display: block;
  padding: 9px 12px;
  line-height: 1.45;
  border-radius: 7px;
  overflow-wrap: anywhere;
}
</style>
