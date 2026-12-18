<script setup lang="ts">
import { useData, withBase } from 'vitepress'
const { theme } = useData()
</script>
<template>
  <div class="library">
    <section class="intro">
      <div>
        <p class="eyebrow">Engineering field notes</p>
        <h1>Engineering Brain</h1>
        <p>
          Explore {{ theme.total.toLocaleString('en-US') }} notes on software and AI engineering, from
          core algorithms to production systems.
        </p>
        <a class="primary" href="#library">Browse the library ↓</a>
      </div>
    </section>
    <section id="library">
      <h2>Knowledge library</h2>
      <div class="cards">
        <a
          v-for="(category, i) in theme.categories"
          :key="category.link"
          :href="withBase(category.link)"
        >
          <span class="eyebrow">{{ String(i + 1).padStart(2, '0') }} / {{ category.count }} notes</span>
          <strong>{{ category.text }}</strong>
        </a>
      </div>
    </section>
  </div>
</template>
