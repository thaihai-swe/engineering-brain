<script setup lang="ts">
import { computed, ref, onMounted } from 'vue'
import { withBase } from 'vitepress'
import { books, total } from '../books.json'
import ViewSwitch from './ViewSwitch.vue'
import { workspace, initialize } from './workspace'
onMounted(initialize)
const filter = ref('')
const normalize = (value: string) =>
  value.normalize('NFD').replace(/\p{M}/gu, '').toLowerCase().replaceAll('đ', 'd')
const query = computed(() => normalize(filter.value.trim()))
const matches = computed(() =>
  books
    .map((book) => ({
      ...book,
      pages: normalize(book.name).includes(query.value)
        ? book.pages
        : book.pages.filter((page) => normalize(page.title).includes(query.value)),
    }))
    .filter((book) => book.pages.length),
)
</script>
<template>
  <main class="books">
    <p class="eyebrow">{{ books.length }} collections · {{ total }} HTML pages</p>
    <h1>Books</h1>
    <p>Choose a book to browse its chapters. Each page opens in a new tab.</p>
    <div class="toolbar">
      <input
        type="search"
        v-model="filter"
        aria-label="Find books and chapters"
        placeholder="Find a book or chapter…"
      /><ViewSwitch v-model="workspace.bookList" />
    </div>
    <p v-if="!matches.length" role="status">No matching books or chapters.</p>
    <div class="shelf" :class="{ rows: workspace.bookList || query }">
      <details v-for="book in matches" :key="book.pages[0].link" :open="!!query">
        <summary>
          <span class="cover" :class="{ illustrated: book.cover }">
            <img v-if="book.cover" :src="withBase(book.cover)" loading="lazy" alt="" />
            <span v-else aria-hidden="true">{{ book.name }}</span>
          </span>
          <strong>{{ book.name }}</strong>
          <small>{{ book.pages.length }} {{ book.pages.length === 1 ? 'page' : 'pages' }}</small>
          <svg width="18" height="18" viewBox="0 0 20 20" aria-hidden="true">
            <path d="m4 7 6 6 6-6" fill="none" stroke="currentColor" stroke-width="1.7" />
          </svg>
        </summary>
        <div class="chapters">
          <a
            v-for="page in book.pages"
            :key="page.link"
            target="_blank"
            rel="noopener noreferrer"
            :href="withBase(page.link)"
            >{{ page.title }}<span aria-hidden="true">↗</span></a
          >
        </div>
      </details>
    </div>
  </main>
</template>
<style scoped>
.books {
  max-width: 1152px;
  margin: auto;
  padding: 50px 24px 96px;
}
h1 {
  font-size: clamp(34px, 5vw, 48px);
  line-height: 1.18;
  letter-spacing: -0.04em;
  font-weight: 740;
  margin: 12px 0;
}
p,
small {
  color: var(--vp-c-text-2);
}
.eyebrow {
  font-weight: 600;
  letter-spacing: 0.1em;
  text-transform: uppercase;
  font-size: 12px;
  color: var(--vp-c-brand-1);
}
.toolbar {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 16px;
  margin: 28px 0;
}
input,
details {
  border: 1px solid var(--vp-c-divider);
  border-radius: 14px;
  overflow: hidden;
}
input {
  background: var(--vp-c-bg-soft);
  padding: 11px 15px;
  min-width: 0;
  width: min(100%, 520px);
  font-size: 16px;
}
.shelf {
  display: grid;
  grid-template-columns: repeat(auto-fill, minmax(min(100%, 300px), 1fr));
  gap: 18px;
  align-items: start;
}
.shelf.rows {
  grid-template-columns: 1fr;
  gap: 10px;
}
summary {
  display: grid;
  grid-template-columns: 1fr auto;
  gap: 8px;
  align-items: center;
  padding: 16px;
  cursor: pointer;
  overflow-wrap: anywhere;
}
summary::-webkit-details-marker {
  display: none;
}
summary:focus-visible {
  outline-offset: -3px;
}
summary strong {
  grid-column: 1/-1;
  line-height: 1.4;
  font-size: 17px;
  letter-spacing: -0.015em;
}
summary svg,
a span {
  color: var(--vp-c-brand-1);
}
.cover {
  grid-column: 1/-1;
  position: relative;
  display: grid;
  align-items: center;
  aspect-ratio: 1.8;
  border-radius: 8px;
  overflow: hidden;
  color: white;
  background: linear-gradient(120deg, #144944, #16847c);
  margin-bottom: 6px;
}
.cover:after {
  content: '';
  position: absolute;
  inset: 0;
  box-shadow:
    inset 9px 0 0 #0002,
    inset 11px 0 0 #fff3;
}
.cover img {
  position: absolute;
  width: 100%;
  height: 100%;
  object-fit: cover;
}
.cover span {
  padding: 18px 26px;
  font:
    600 21px/1.25 Georgia,
    serif;
  text-wrap: balance;
}
details:nth-child(3n + 2) .cover {
  background: linear-gradient(120deg, #202f59, #43629c);
}
details:nth-child(3n) .cover {
  background: linear-gradient(120deg, #5f372f, #955342);
}
details:hover,
details[open] {
  border-color: var(--vp-c-brand-1);
}
details[open] summary svg {
  transform: rotate(180deg);
}
.chapters {
  max-height: 55dvh;
  overflow: auto;
}
a {
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 12px;
  line-height: 1.5;
  padding: 13px 16px;
  border-top: 1px solid var(--vp-c-divider);
  font-size: 14px;
  overflow-wrap: anywhere;
}
a:hover,
a:focus-visible {
  background: var(--vp-c-bg-soft);
  color: var(--vp-c-brand-1);
  outline-offset: -3px;
}
.rows summary {
  grid-template-columns: 56px 1fr auto;
  gap: 2px 14px;
}
.rows .cover {
  grid-column: 1;
  grid-row: 1/3;
  aspect-ratio: 1;
  margin: 0;
}
.rows .cover span {
  display: none;
}
.rows strong,
.rows small {
  grid-column: 2;
}
.rows svg {
  grid-column: 3;
  grid-row: 1/3;
}
@media (max-width: 500px) {
  .books {
    padding: 32px 16px;
  }
  .rows summary {
    grid-template-columns: 36px 1fr auto;
    gap: 6px;
    padding: 10px;
  }
  .rows strong {
    font-size: 15px;
  }
}
</style>
