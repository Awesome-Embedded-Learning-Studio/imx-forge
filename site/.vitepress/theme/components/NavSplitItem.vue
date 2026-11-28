<script setup lang="ts">
// 顶栏「可点击 + 可展开」的复合导航项。
//
// VitePress 内置的 VPNavBarMenu 用 `'link' in item` 做判定:同一项既有 link 又有
// items 时,只渲染链接、丢掉二级菜单。这里把两者拆成两个可点击区域 —— 文字是链接
// (直达分区总览),右侧小箭头负责展开二级菜单(悬停即开)。
//
// 两种面板:
//   items   → 内置 VPMenu,单项下拉(参考 / 更多这类四五个链接的组)
//   columns → 四列 mega 面板(教程把 7 个学习分区摊成一屏,不用一层层点)
// mega 面板用 fixed 居中:教程项在最左边,如果按普通下拉右对齐会伸出视口左侧;
// 固定宽度改成 min(760px, 100vw - 32px),从 768 到 1440 都不会顶到边。
import { computed, onBeforeUnmount, onMounted, ref } from 'vue'
import { withBase } from 'vitepress'
import VPNavBarMenuLink from 'vitepress/dist/client/theme-default/components/VPNavBarMenuLink.vue'
import VPMenu from 'vitepress/dist/client/theme-default/components/VPMenu.vue'
import type { NavMegaColumn } from '../../../config/schema'

const props = defineProps<{
  item: {
    text: string
    link: string
    items?: any[]
    columns?: NavMegaColumn[]
    footer?: { text: string; link: string }
    activeMatch?: string
  }
}>()

// 文字部分交给内置链接组件渲染,高亮/activeMatch/外链 target 等行为与之完全一致。
const linkItem = computed(() => ({
  text: props.item.text,
  link: props.item.link,
  activeMatch: props.item.activeMatch,
}))

const isMega = computed(() => !!props.item.columns?.length)

const open = ref(false)
const root = ref<HTMLElement | null>(null)

function closeOnOutside(e: MouseEvent) {
  if (open.value && root.value && !root.value.contains(e.target as Node)) {
    open.value = false
  }
}

function closeOnEscape(e: KeyboardEvent) {
  if (e.key === 'Escape') open.value = false
}

onMounted(() => {
  document.addEventListener('click', closeOnOutside)
  document.addEventListener('keydown', closeOnEscape)
})

onBeforeUnmount(() => {
  document.removeEventListener('click', closeOnOutside)
  document.removeEventListener('keydown', closeOnEscape)
})
</script>

<template>
  <div
    ref="root"
    class="VPNavBarMenuSplit"
    @mouseenter="open = true"
    @mouseleave="open = false"
  >
    <VPNavBarMenuLink :item="linkItem" />

    <button
      type="button"
      class="VPNavBarMenuSplit-caret"
      aria-haspopup="true"
      :aria-expanded="open"
      :aria-label="`${item.text} 子目录`"
      @click.stop="open = !open"
    >
      <span class="vpi-chevron-down" />
    </button>

    <div
      class="VPNavBarMenuSplit-menu"
      :class="{ open, 'is-mega': isMega }"
    >
      <div v-if="isMega" class="split-mega">
        <div class="split-mega__grid">
          <div
            v-for="col in item.columns"
            :key="col.title"
            class="split-mega__col"
          >
            <p class="split-mega__title">{{ col.title }}</p>
            <ul class="split-mega__links">
              <li v-for="l in col.links" :key="l.link">
                <a :href="withBase(l.link)" @click="open = false">{{ l.text }}</a>
              </li>
            </ul>
          </div>
        </div>
        <a
          v-if="item.footer"
          class="split-mega__footer"
          :href="withBase(item.footer.link)"
          @click="open = false"
        >
          {{ item.footer.text }}
          <span aria-hidden="true">→</span>
        </a>
      </div>
      <VPMenu v-else :items="item.items ?? []" />
    </div>
  </div>
</template>

<style scoped>
.VPNavBarMenuSplit {
  position: relative;
  display: flex;
  align-items: center;
}

/* 收紧文字与小箭头之间的间距,同时保留右侧 12px 与相邻导航项的呼吸感 */
.VPNavBarMenuSplit :deep(.VPNavBarMenuLink) {
  padding-right: 2px;
}

.VPNavBarMenuSplit-caret {
  display: flex;
  align-items: center;
  height: var(--vp-nav-height);
  padding: 0 12px 0 4px;
  font-size: 14px;
  color: var(--vp-c-text-2);
  transition: color 0.25s;
}

.VPNavBarMenuSplit:hover .VPNavBarMenuSplit-caret,
.VPNavBarMenuSplit-caret[aria-expanded='true'] {
  color: var(--vp-c-brand-1);
}

.VPNavBarMenuSplit-menu {
  position: absolute;
  top: calc(var(--vp-nav-height) / 2 + 20px);
  right: 0;
  opacity: 0;
  visibility: hidden;
  transition: opacity 0.25s, visibility 0.25s;
}

.VPNavBarMenuSplit-menu.open {
  opacity: 1;
  visibility: visible;
}

/* ── mega 面板:右对齐到视口右边距,紧挨导航下方 ──
   不居中:教程项本身在右侧,面板从它正下方展开,鼠标不用横穿半屏。 */
.VPNavBarMenuSplit-menu.is-mega {
  position: fixed;
  top: var(--vp-nav-height);
  right: 24px;
  left: auto;
  width: min(760px, calc(100vw - 32px));
  z-index: 40;
}

.split-mega {
  padding: 20px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 14px;
  background: var(--vp-c-bg-elv);
  box-shadow:
    0 16px 40px rgba(0, 0, 0, 0.1),
    0 2px 8px rgba(0, 0, 0, 0.06);
}

.split-mega__grid {
  display: grid;
  grid-template-columns: repeat(4, minmax(0, 1fr));
  gap: 18px 20px;
}

.split-mega__title {
  margin: 0 0 8px;
  padding-bottom: 6px;
  border-bottom: 1px solid var(--vp-c-divider);
  font-size: 13px;
  font-weight: 700;
  line-height: 1.4;
  color: var(--vp-c-text-1);
}

.split-mega__links {
  margin: 0;
  padding: 0;
  list-style: none;
}

.split-mega__links a {
  display: block;
  padding: 4px 0;
  font-size: 13px;
  line-height: 1.45;
  color: var(--vp-c-text-2);
  text-decoration: none;
  transition: color 0.2s;
}

.split-mega__links a:hover {
  color: var(--vp-c-brand-1);
}

.split-mega__col:last-child {
  padding: 10px 12px;
  border-radius: 10px;
  background: var(--vp-c-brand-soft);
}

.split-mega__col:last-child .split-mega__title {
  border-bottom-color: transparent;
  color: var(--vp-c-brand-1);
}

.split-mega__footer {
  display: flex;
  align-items: center;
  gap: 6px;
  margin-top: 16px;
  padding-top: 12px;
  border-top: 1px solid var(--vp-c-divider);
  font-size: 13px;
  font-weight: 600;
  color: var(--vp-c-brand-1);
  text-decoration: none;
}

.split-mega__footer:hover {
  color: var(--vp-c-brand-2);
}
</style>
