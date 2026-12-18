<script setup lang="ts">
import { useData, withBase } from 'vitepress'
import { computed, onMounted } from 'vue'
import { initialize, workspace } from './workspace'
onMounted(initialize)
function openSearch() {
  window.dispatchEvent(new Event('open-search'))
}
const categories = computed(() =>
  workspace.byCount
    ? [...theme.value.categories].sort((a, b) => b.count - a.count)
    : theme.value.categories,
)
const { theme } = useData()
</script>
<template>
  <div class="library">
    <section class="intro">
      <div>
        <p class="eyebrow">Engineering field notes</p>
        <h1>Engineering Brain</h1>
        <p>
          {{ theme.total.toLocaleString('en-US') }} documents across {{ categories.length }} knowledge
          domains
        </p>
        <button class="hero-search" @click="openSearch">Search engineering knowledge…</button>
      </div>
    </section>
    <section id="library">
      <div class="library-head">
        <h2>Knowledge library</h2>
        <select aria-label="Sort categories" v-model="workspace.byCount">
          <option :value="false">Name A–Z</option>
          <option :value="true">Most documents</option></select
        ><button @click="workspace.list = !workspace.list">
          {{ workspace.list ? 'Grid view' : 'List view' }}
        </button>
      </div>
      <div class="cards" :class="{ compact: workspace.list }">
        <a v-for="(category, i) in categories" :key="category.link" :href="withBase(category.link)">
          <span class="eyebrow">{{ String(i + 1).padStart(2, '0') }} / {{ category.count }} notes</span>
          <strong>{{ category.text }}</strong>
        </a>
      </div>
    </section>
  </div>
</template>
