<script setup lang="ts">
import { useData } from 'vitepress'
import { computed, nextTick, onMounted, reactive, ref, watch } from 'vue'
import Branches from './Branches.vue'

const { theme, page, frontmatter } = useData()
const current = computed(() => '/' + page.value.relativePath.replace(/index\.md$/, ''))
const expanded = reactive(new Set<string>())
const panel = ref<HTMLElement>()
function reveal() {
  for (const crumb of frontmatter.value.crumbs ?? []) expanded.add(crumb.link)
  nextTick(() => {
    const active = panel.value?.querySelector<HTMLElement>('[aria-current="page"]')
    const sidebar = panel.value?.closest('.VPSidebar')
    if (!active || !sidebar) return
    const y = active.getBoundingClientRect().top
    if (y < 125 || y + active.offsetHeight > sidebar.clientHeight - 24) {
      sidebar.scrollTop += y - sidebar.clientHeight / 2
    }
  })
}
function toggle(link: string) {
  if (expanded.has(link)) expanded.delete(link)
  else expanded.add(link)
}
watch(current, reveal, { immediate: true })
onMounted(reveal)
</script>

<template>
  <div ref="panel" class="explorer">
    <div class="explorer-tools">
      <strong>Explorer</strong>
      <button title="Reveal current document" @click="reveal">Locate</button>
      <button :disabled="!expanded.size" @click="expanded.clear()">Collapse all</button>
    </div>
    <Branches :nodes="theme.tree" :current="current" :expanded="expanded" @toggle="toggle" />
  </div>
</template>
