<script setup lang="ts">
import { ref, onMounted, onUnmounted } from 'vue'
import { useData } from 'vitepress'
import { initialize, workspace, type Position } from './workspace'
const { page, frontmatter } = useData()
const link = '/' + page.value.relativePath.replace(/index\.md$/, '')
const progress = ref(0),
  resume = ref<Position>(),
  top = ref(false)
let article: HTMLElement,
  headings: HTMLElement[] = [],
  timer: number,
  frame = 0
function update() {
  const rect = article.getBoundingClientRect()
  progress.value = Math.min(
    1,
    Math.max(0, (100 - rect.top) / Math.max(1, rect.height - innerHeight + 100)),
  )
  top.value = scrollY > innerHeight
}
function schedule() {
  if (!frame)
    frame = requestAnimationFrame(() => {
      frame = 0
      update()
    })
}
function save() {
  if (!article.isConnected || resume.value) return
  if (progress.value < 0.02 || progress.value > 0.99) {
    delete workspace.positions[link]
    return
  }
  const h = headings.findLast((el) => el.offsetHeight && el.getBoundingClientRect().top <= 115)
  workspace.positions[link] = {
    fraction: progress.value,
    id: h?.id || '',
    offset: h ? 110 - h.getBoundingClientRect().top : 0,
  }
}
function scroll() {
  schedule()
  clearTimeout(timer)
  timer = window.setTimeout(save, 350)
}
function go() {
  const point = resume.value!
  const heading = document.getElementById(point.id)
  const y = heading
    ? heading.getBoundingClientRect().top + point.offset - 110
    : article.getBoundingClientRect().top +
      point.fraction * (article.offsetHeight - innerHeight + 100) -
      100
  resume.value = undefined
  window.scrollBy(0, y)
}
function up() {
  window.scrollTo(0, 0)
}
onMounted(() => {
  initialize()
  article = document.querySelector('article.note')!
  headings = Array.from(article.querySelectorAll('h2[id],h3[id],h4[id]'))
  if (!location.hash && scrollY < 100) resume.value = workspace.positions[link]
  update()
  window.addEventListener('scroll', scroll, { passive: true })
  window.addEventListener('resize', update)
  window.addEventListener('pagehide', save)
})
onUnmounted(() => {
  clearTimeout(timer)
  cancelAnimationFrame(frame)
  window.removeEventListener('scroll', scroll)
  window.removeEventListener('resize', update)
  window.removeEventListener('pagehide', save)
})
function dismiss() {
  resume.value = undefined
  delete workspace.positions[link]
}
</script>
<template>
  <div
    class="reading-progress"
    role="progressbar"
    aria-label="Reading progress"
    aria-valuemin="0"
    aria-valuemax="100"
    :aria-valuenow="Math.round(progress * 100)"
  >
    <span :style="{ transform: `scaleX(${progress})` }"></span>
  </div>
  <div class="reading-meta">
    <span v-if="frontmatter.words"
      >{{ Math.ceil(frontmatter.words / 220) }} min read ·
      {{ frontmatter.words.toLocaleString('en-US') }} words</span
    ><span v-if="frontmatter.updated">Updated {{ frontmatter.updated }}</span>
  </div>
  <div v-if="resume" class="resume">
    <button @click="go">Continue reading</button><button @click="dismiss">Dismiss</button>
  </div>
  <button v-if="top" class="back-top" title="Back to top" @click="up">↑</button>
</template>
