<script setup lang="ts">
import { onMounted, onUnmounted, reactive, watch } from 'vue'
const key = 'engineering-brain:reader'
const options = reactive({ left: true, right: true, size: 16 })
function apply() {
  const root = document.documentElement
  root.classList.toggle('hide-explorer', !options.left)
  root.classList.toggle('hide-outline', !options.right)
  root.style.setProperty('--reading-size', `${options.size}px`)
}
onMounted(() => {
  try {
    const saved = JSON.parse(localStorage.getItem(key) || '{}')
    options.left = saved.left !== false
    options.right = saved.right !== false
    if (Number.isInteger(saved.size) && saved.size >= 14 && saved.size <= 24) options.size = saved.size
  } catch {
    /* Storage may be disabled. */
  }
  apply()
})
watch(options, () => {
  apply()
  try {
    localStorage.setItem(key, JSON.stringify(options))
  } catch {
    /* Keep session settings. */
  }
})
onUnmounted(() => {
  document.documentElement.classList.remove('hide-explorer', 'hide-outline')
  document.documentElement.style.removeProperty('--reading-size')
})
</script>
<template>
  <div class="reader-tools" role="group" aria-label="Reading controls">
    <button
      class="left-panel"
      :aria-expanded="options.left"
      aria-controls="VPSidebarNav"
      :title="options.left ? 'Hide sidebar' : 'Show sidebar'"
      @click="options.left = !options.left"
    >
      <svg viewBox="0 0 20 20" aria-hidden="true">
        <rect x="2" y="3" width="16" height="14" rx="2" />
        <path d="M8 3v14" />
      </svg>
    </button>
    <button popovertarget="font-controls" title="Text size" aria-label="Text size">Aa</button>
    <div id="font-controls" popover>
      <div class="font-row">
        <button title="Decrease text size" :disabled="options.size <= 14" @click="options.size--">
          A−
        </button>
        <output>{{ options.size }} px</output>
        <button title="Increase text size" :disabled="options.size >= 24" @click="options.size++">
          A+
        </button>
        <button @click="options.size = 16">Reset</button>
      </div>
    </div>
    <button
      class="right-panel"
      :aria-expanded="options.right"
      :title="options.right ? 'Hide table of contents' : 'Show table of contents'"
      @click="options.right = !options.right"
    >
      <svg viewBox="0 0 20 20" aria-hidden="true">
        <rect x="2" y="3" width="16" height="14" rx="2" />
        <path d="M12 3v14" />
      </svg>
    </button>
  </div>
</template>
<style scoped>
.reader-tools,
.font-row {
  display: flex;
  align-items: center;
  gap: 3px;
  font-size: 14px;
  font-weight: 550;
}
.reader-tools {
  margin: 0 12px;
}
button {
  display: grid;
  place-items: center;
  min-width: 34px;
  min-height: 36px;
  padding: 0 6px;
  border-radius: 7px;
  color: var(--vp-c-text-2);
}
button:hover:not(:disabled),
button[aria-expanded='true'] {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
button:disabled {
  opacity: 0.45;
}
svg {
  width: 19px;
  fill: none;
  stroke: currentColor;
  stroke-width: 1.6;
}
#font-controls {
  position: fixed;
  inset: calc(var(--vp-nav-height) + 6px) 0 auto;
  margin: 0 auto;
  padding: 8px;
  border-radius: 12px;
  border: 1px solid var(--vp-c-divider);
  color: var(--vp-c-text-1);
  background: var(--vp-c-bg);
  box-shadow: var(--vp-shadow-3);
}
.font-row button {
  min-width: 44px;
  min-height: 42px;
  background: var(--vp-c-bg-soft);
}
output {
  text-align: center;
  min-width: 60px;
  font-variant-numeric: tabular-nums;
}
@media (max-width: 1279px) {
  .right-panel {
    display: none;
  }
}
@media (max-width: 959px) {
  .left-panel {
    display: none;
  }
  .reader-tools {
    margin: 0;
  }
}
</style>
