<script setup lang="ts">
import { useData, withBase } from 'vitepress'
import { computed, onMounted } from 'vue'
import { initialize, workspace } from './workspace'
import { accent, domain } from './domains'
import ViewSwitch from './ViewSwitch.vue'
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
        <span class="eyebrow">Engineering knowledge library</span>
        <h1>Engineering Brain</h1>
        <p>
          {{ theme.total.toLocaleString('en-US') }} documents across {{ categories.length }} knowledge
          domains
        </p>
        <button class="hero-search" @click="openSearch">
          <svg
            viewBox="0 0 20 20"
            width="20"
            stroke="currentColor"
            stroke-width="1.6"
            fill="none"
            aria-hidden="true"
          >
            <circle cx="8" cy="8" r="6" />
            <path d="m13 13 5 5" />
          </svg>
          Search engineering knowledge…
        </button>
        <nav class="hero-links" aria-label="Quick access">
          <a :href="withBase('/#library')">Browse library</a>
          <a :href="withBase('/docs/roadmaps/')">Study roadmaps</a>
          <a :href="withBase('/books/')">Books shelf</a>
        </nav>
      </div>
    </section>
    <section id="library">
      <div class="library-head">
        <h2>Knowledge library</h2>
        <select aria-label="Sort categories" v-model="workspace.byCount">
          <option :value="false">Name A–Z</option>
          <option :value="true">Most documents</option>
        </select>
        <ViewSwitch v-model="workspace.list" />
      </div>
      <div class="cards" :class="{ compact: workspace.list }">
        <a
          v-for="category in categories"
          :key="category.link"
          :href="withBase(category.link)"
          :style="{ '--domain-accent': accent(category.link) }"
        >
          <svg
            class="domain-icon"
            viewBox="0 0 24 24"
            width="42"
            height="42"
            fill="none"
            stroke="currentColor"
            stroke-width="1.65"
            stroke-linejoin="round"
            stroke-linecap="round"
            aria-hidden="true"
          >
            <path :d="domain(category.link)[0]" />
          </svg>
          <strong>{{ category.text }}</strong>
          <p>{{ domain(category.link)[1] }}</p>
          <span>{{ category.count }} {{ category.count === 1 ? 'note' : 'notes' }}</span
          ><i aria-hidden="true">→</i>
        </a>
      </div>
    </section>
  </div>
</template>

<style scoped>
.intro {
  padding: clamp(40px, 6vw, 76px) 0;
  background: radial-gradient(ellipse closest-side, var(--vp-c-brand-soft), transparent);
}
.intro h1 {
  margin: 0 0 12px;
}
.hero-search {
  display: flex;
  gap: 12px;
  align-items: center;
  background: var(--vp-c-bg);
  border-radius: 14px;
  line-height: 1.4;
  box-shadow: 0 5px 20px #1025370c;
}
.hero-search svg {
  color: var(--vp-c-brand-1);
  flex: none;
}
.hero-links {
  display: flex;
  justify-content: center;
  flex-wrap: wrap;
  gap: 8px;
  margin-top: 18px;
}
.hero-links a {
  padding: 7px 14px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 999px;
  background: var(--vp-c-bg-soft);
  font-size: 13px;
  font-weight: 550;
  color: var(--vp-c-text-1);
  transition:
    border-color 0.2s,
    color 0.2s,
    background 0.2s;
}
.hero-links a:hover {
  border-color: var(--vp-c-brand-1);
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
.hero-search:hover,
.cards a:hover {
  border-color: var(--vp-c-brand-1);
  box-shadow: 0 6px 24px #1025370d;
}
.cards a {
  background: var(--vp-c-bg);
  display: grid;
  grid-template-columns: 1fr auto;
  grid-template-rows: auto auto 1fr auto;
  gap: 10px 12px;
  align-items: start;
  transition:
    background 0.2s,
    border-color 0.2s,
    box-shadow 0.2s,
    transform 0.2s;
}
.cards a:hover {
  transform: translateY(-2px);
}
.domain-icon {
  color: var(--domain-accent, var(--vp-c-brand-1));
  background: color-mix(in srgb, var(--domain-accent, var(--vp-c-brand-1)) 13%, transparent);
  border-radius: var(--eb-radius, 12px);
  padding: 9px;
}
.dark .domain-icon {
  color: color-mix(in srgb, var(--domain-accent, var(--vp-c-brand-1)) 58%, white);
}
.cards strong,
.cards p {
  grid-column: 1/-1;
  margin: 0;
}
.cards p {
  color: var(--vp-c-text-2);
  font-size: 14px;
  line-height: 1.6;
  margin-bottom: 10px;
}
.cards span,
.cards i {
  align-self: center;
  color: var(--vp-c-brand-1);
  font-weight: 600;
  font-size: 13px;
  font-variant-numeric: tabular-nums;
}
.cards i {
  font-style: normal;
  font-size: 19px;
}
.cards.compact a {
  grid-template-columns: auto 1fr auto auto;
  grid-template-rows: auto;
  align-items: center;
  padding: 12px 16px;
}
.cards.compact strong {
  grid-column: auto;
  font-size: 16px;
}
.compact p {
  display: none;
}
.compact .domain-icon {
  height: 34px;
  width: 34px;
  padding: 7px;
}
@media (prefers-reduced-motion: reduce) {
  .cards a,
  .hero-links a {
    transition: none;
  }
  .cards a:hover {
    transform: none;
  }
}
@media (max-width: 540px) {
  .cards.compact a {
    grid-template-columns: auto 1fr auto;
    padding: 10px;
  }
  .compact i {
    display: none;
  }
  .hero-search {
    font-size: 14px;
  }
}
</style>
