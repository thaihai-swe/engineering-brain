<script setup lang="ts">
import { onMounted, onUnmounted, reactive, watch, ref } from 'vue'
import { initialize, workspace } from './workspace'
const focus = ref(false)
function toggleFocus() {
  focus.value = !focus.value
  apply()
}
const key = 'engineering-brain:reader'
const options = reactive({ left: true, right: true, size: 16, leading: 1.78, serif: false })
const serifStack = 'Georgia, "Iowan Old Style", "Palatino Linotype", serif'
function apply() {
  const root = document.documentElement
  root.classList.toggle('hide-explorer', focus.value || !options.left)
  root.classList.toggle('hide-outline', focus.value || !options.right)
  root.style.setProperty('--reading-size', `${options.size}px`)
  root.style.setProperty('--reading-leading', String(options.leading))
  if (options.serif) root.style.setProperty('--reading-font', serifStack)
  else root.style.removeProperty('--reading-font')
}
watch(
  () => workspace.paper,
  (value) => document.documentElement.classList.toggle('paper', value),
)
onMounted(() => {
  initialize()
  document.documentElement.classList.toggle('paper', workspace.paper)
  try {
    const saved = JSON.parse(localStorage.getItem(key) || '{}')
    options.left = saved.left !== false
    options.right = saved.right !== false
    if (Number.isInteger(saved.size) && saved.size >= 14 && saved.size <= 24) options.size = saved.size
    if (Number.isFinite(saved.leading) && saved.leading >= 1.4 && saved.leading <= 2.2)
      options.leading = saved.leading
    options.serif = saved.serif === true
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
  const root = document.documentElement
  root.classList.remove('hide-explorer', 'hide-outline', 'paper')
  for (const name of ['--reading-size', '--reading-leading', '--reading-font'])
    root.style.removeProperty(name)
})
function resetOptions() {
  options.size = 16
  options.leading = 1.78
  options.serif = false
}
function togglePanel(side: 'left' | 'right') {
  if (focus.value) {
    toggleFocus()
    return
  }
  options[side] = !options[side]
}
</script>
<template>
  <div class="reader-tools" role="group" aria-label="Reading controls">
    <button
      class="left-panel"
      :aria-expanded="options.left"
      aria-controls="VPSidebarNav"
      :title="options.left ? 'Hide sidebar' : 'Show sidebar'"
      @click="togglePanel('left')"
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
        <button @click="resetOptions">Reset</button>
      </div>
      <div class="font-row leading-row">
        <label
          >Line height
          <select v-model.number="options.leading" aria-label="Line height">
            <option :value="1.6">Compact</option>
            <option :value="1.78">Comfortable</option>
            <option :value="2">Relaxed</option>
          </select></label
        ><button :aria-pressed="options.serif" @click="options.serif = !options.serif">
          Serif
        </button>
      </div>
      <button class="focus" :aria-pressed="focus" @click="toggleFocus">
        {{ focus ? 'Exit focus' : 'Focus mode' }}
      </button>
      <button :aria-pressed="workspace.paper" @click="workspace.paper = !workspace.paper">
        Paper (light)
      </button>
    </div>
    <button
      class="right-panel"
      :aria-expanded="options.right"
      :title="options.right ? 'Hide table of contents' : 'Show table of contents'"
      @click="togglePanel('right')"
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
.leading-row {
  justify-content: center;
  margin-top: 6px;
  font-size: 12px;
  color: var(--vp-c-text-2);
}
.leading-row label {
  display: flex;
  align-items: center;
  gap: 6px;
}
.leading-row select {
  min-height: 34px;
  padding: 0 8px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 7px;
  color: var(--vp-c-text-1);
  background: var(--vp-c-bg-soft);
}
.leading-row button {
  min-height: 34px;
  padding: 0 10px;
  background: var(--vp-c-bg-soft);
  font-size: 12px;
}
.leading-row button[aria-pressed='true'] {
  color: var(--vp-c-brand-1);
  background: var(--vp-c-brand-soft);
}
@media (max-width: 1279px) {
  .right-panel {
    display: none;
  }
}
@media (max-width: 959px) {
  .focus,
  .left-panel {
    display: none;
  }
  .reader-tools {
    margin: 0;
  }
}
#font-controls {
  max-width: 94vw;
  text-align: center;
}
#font-controls > button {
  display: inline-block;
  margin: 6px 4px 0;
}
#font-controls button[aria-pressed='true'] {
  color: var(--vp-c-brand-1);
}
@media (max-width: 959px) {
  #font-controls > .focus {
    display: none;
  }
}
</style>
