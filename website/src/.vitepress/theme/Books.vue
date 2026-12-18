<script setup lang="ts">
import { computed, ref } from 'vue'
import { withBase } from 'vitepress'
import { books, total } from '../books.json'
const filter = ref('')
const normalize = (value: string) =>
  value.normalize('NFD').replace(/\p{M}/gu, '').toLowerCase().replaceAll('đ', 'd')
const query = computed(() => normalize(filter.value.trim()))
const matches = computed(() =>
  books
    .map((book) => ({
      name: book.name,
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
    <input
      type="search"
      v-model="filter"
      aria-label="Find books and chapters"
      placeholder="Find a book or chapter…"
    />
    <p v-if="!matches.length" role="status">No matching books or chapters.</p>
    <details v-for="book in matches" :key="book.name" :open="!!query">
      <summary>
        {{ book.name }} <small>{{ book.pages.length }}</small>
      </summary>
      <a
        v-for="page in book.pages"
        :key="page.link"
        target="_blank"
        rel="noopener noreferrer"
        :href="withBase(page.link)"
        >{{ page.title }}<span aria-hidden="true">↗</span></a
      >
    </details>
  </main>
</template>
<style scoped>
.books {
  max-width: 900px;
  margin: 0 auto;
  padding: 56px 22px 96px;
}
h1 {
  font-size: 38px;
  line-height: 1.2;
  letter-spacing: -0.035em;
  font-weight: 740;
  margin: 10px 0;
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
input,
details {
  width: 100%;
  border: 1px solid var(--vp-c-divider);
  border-radius: 12px;
}
input {
  background: var(--vp-c-bg-soft);
  padding: 12px 16px;
  margin: 24px 0;
  font-size: 16px;
}
details {
  margin-bottom: 12px;
  overflow-wrap: anywhere;
}
summary {
  padding: 16px;
  cursor: pointer;
  font-weight: 600;
}
summary:hover,
details[open] summary,
span {
  color: var(--vp-c-brand-1);
}
small {
  float: right;
  font-size: 12px;
  background: var(--vp-c-bg-soft);
  border-radius: 6px;
  padding: 0 7px;
}
a {
  display: flex;
  justify-content: space-between;
  gap: 12px;
  align-items: center;
  padding: 12px 18px 12px 32px;
  border-top: 1px solid var(--vp-c-divider);
  font-size: 15px;
}
a:hover {
  background: var(--vp-c-bg-soft);
}
</style>
