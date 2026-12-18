<script setup lang="ts">
const list = defineModel<boolean>({ required: true })
</script>
<template>
  <div class="views" role="group" aria-label="Display mode">
    <button
      v-for="option in [false, true]"
      :key="String(option)"
      :title="option ? 'List view' : 'Grid view'"
      :aria-label="option ? 'List view' : 'Grid view'"
      :aria-pressed="option === list"
      @click="list = option"
    >
      <svg
        viewBox="0 0 20 20"
        width="18"
        stroke="currentColor"
        fill="none"
        stroke-width="1.6"
        stroke-linejoin="round"
        stroke-linecap="round"
        aria-hidden="true"
      >
        <path
          :d="
            option
              ? 'M3 5h1m4 0h9M3 10h1m4 0h9M3 15h1m4 0h9'
              : 'M3 3h5v5H3zM12 3h5v5h-5zM3 12h5v5H3zM12 12h5v5h-5z'
          "
        />
      </svg>
    </button>
  </div>
</template>
<style scoped>
.views {
  display: flex;
  border: 1px solid var(--vp-c-divider);
  border-radius: 10px;
  padding: 3px;
  gap: 2px;
}
.views button {
  display: grid;
  place-items: center;
  width: 34px;
  height: 32px;
  border-radius: 6px;
  color: var(--vp-c-text-2);
}
.views button[aria-pressed='true'],
.views button:hover {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
</style>
