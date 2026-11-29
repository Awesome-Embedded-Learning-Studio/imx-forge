<script setup lang="ts">
import { computed, onBeforeUnmount, onMounted, ref } from 'vue'

/**
 * DirTree 目录树:把 Markdown 列表画成目录视图。
 * 头带是路径(等宽,点一下复制)+ 说明(可选),正文是作者在容器里写的列表,
 * 每项「名字 — 注释」:名字等宽,注释灰字;名字以 / 结尾的画文件夹图标,
 * 其余画文件图标。超过折叠阈值(默认 12 项)默认收起,按钮展开。
 *
 * 容器里的列表走 markdown-it 完整渲染链进默认 slot,所以 GitHub / Typora /
 * pandoc 看到的就是一个 <div> 包着的 <ul>,信息一字不丢;本组件只加图标、
 * 折叠和复制,不承载内容。SSG 预渲染时折叠状态由 defaultOpen 决定,
 * 静态 HTML 完整可读(折叠只是 visually-hidden,不卸载 DOM)。
 */
const props = withDefaults(
  defineProps<{
    /** 目录路径,画在头带,点一下复制 */
    path?: string
    /** 路径右侧的说明,灰字 */
    note?: string
    /** 超过这么多项默认收起 */
    collapseAt?: number
  }>(),
  { collapseAt: 12 },
)

const COPIED_MS = 1600
const copied = ref(false)
let timer: ReturnType<typeof setTimeout> | undefined

async function copyPath(): Promise<void> {
  const value = props.path
  if (!value) return
  try {
    await navigator.clipboard.writeText(value)
    copied.value = true
    clearTimeout(timer)
    timer = setTimeout(() => {
      copied.value = false
    }, COPIED_MS)
  } catch {
    // 剪贴板不可用(非安全上下文/权限拒绝):静默,路径本身始终可见。
  }
}

// 列表项数:挂载后数 slot 里的 <li>,决定初始折叠。SSR 阶段拿不到 DOM,
// 先按「不折叠」渲染,hydration 后再按真实项数收起,避免预渲染和客户端不一致。
const root = ref<HTMLElement | null>(null)
const itemCount = ref(0)
const open = ref(true)
onMounted(() => {
  const n = root.value?.querySelectorAll('li').length ?? 0
  itemCount.value = n
  if (n > props.collapseAt) open.value = false
})
onBeforeUnmount(() => clearTimeout(timer))

const collapsible = computed(() => itemCount.value > props.collapseAt)
</script>

<template>
  <div ref="root" class="vp-dir-tree">
    <div v-if="path || note" class="vp-dt-head">
      <svg class="vp-dt-icon" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
        <path d="M3 7a2 2 0 0 1 2-2h4l2 2h8a2 2 0 0 1 2 2v8a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2z" />
      </svg>
      <button
        v-if="path"
        type="button"
        class="vp-dt-path"
        :class="{ 'vp-dt-path--copied': copied }"
        :aria-label="`复制路径 ${path}`"
        @click="copyPath"
      >
        <code>{{ path }}</code>
        <span class="vp-dt-hint" aria-live="polite">{{ copied ? '已复制' : '复制' }}</span>
      </button>
      <span v-if="note" class="vp-dt-note">{{ note }}</span>
      <button
        v-if="collapsible"
        type="button"
        class="vp-dt-toggle"
        :aria-expanded="open"
        @click="open = !open"
      >
        {{ open ? '收起' : `展开 ${itemCount} 项` }}
      </button>
    </div>
    <div class="vp-dt-body" :class="{ 'vp-dt-body--folded': collapsible && !open }">
      <slot />
    </div>
  </div>
</template>

<style scoped>
.vp-dir-tree {
  margin: 16px 0;
  border: 1px solid var(--vp-c-border);
  border-radius: 8px;
  background-color: var(--vp-c-bg-soft);
  overflow: hidden;
}

.vp-dt-head {
  display: flex;
  align-items: center;
  gap: 8px;
  padding: 8px 12px;
  border-bottom: 1px solid var(--vp-c-divider);
  font-size: 13px;
  min-width: 0;
}

.vp-dt-icon {
  width: 16px;
  height: 16px;
  flex: none;
  color: var(--vp-c-text-2);
}

.vp-dt-path {
  display: inline-flex;
  align-items: center;
  gap: 6px;
  border: 0;
  background: transparent;
  padding: 0;
  cursor: pointer;
  color: var(--vp-c-text-1);
  font: inherit;
  min-width: 0;
}

.vp-dt-path code {
  font-family: var(--vp-font-family-mono);
  font-size: 12.5px;
  background: transparent;
  padding: 0;
  white-space: nowrap;
  overflow: hidden;
  text-overflow: ellipsis;
}

.vp-dt-hint {
  font-size: 11px;
  color: var(--vp-c-text-3);
  opacity: 0;
  transition: opacity 0.2s;
  white-space: nowrap;
}

.vp-dt-path:hover .vp-dt-hint,
.vp-dt-path--copied .vp-dt-hint {
  opacity: 1;
}

.vp-dt-path--copied code {
  color: var(--vp-c-brand-1);
}

.vp-dt-note {
  color: var(--vp-c-text-2);
  flex: 1;
  min-width: 0;
  overflow: hidden;
  text-overflow: ellipsis;
  white-space: nowrap;
}

.vp-dt-toggle {
  flex: none;
  font-size: 12px;
  border: 1px solid var(--vp-c-border);
  background: var(--vp-c-bg);
  color: var(--vp-c-text-2);
  border-radius: 6px;
  padding: 2px 10px;
  cursor: pointer;
  white-space: nowrap;
}

.vp-dt-toggle:hover {
  color: var(--vp-c-text-1);
  border-color: var(--vp-c-brand-1);
}

/* ── 正文:列表就是普通 <ul>,这里只加图标和排版 ── */
.vp-dt-body {
  padding: 10px 14px 12px;
}

.vp-dt-body--folded {
  /* 折叠用 max-height 而不是 v-if:DOM 留着,SSR 输出和预渲染完整,搜索引擎与
     纯文本阅读器照样读到全部条目;overflow 裁掉视觉高度。 */
  max-height: 0;
  padding-top: 0;
  padding-bottom: 0;
  overflow: hidden;
}

.vp-dt-body :deep(ul) {
  margin: 0;
  padding-left: 0;
  list-style: none;
}

.vp-dt-body :deep(li) {
  position: relative;
  padding-left: 22px;
  line-height: 1.75;
  font-size: 13.5px;
}

.vp-dt-body :deep(li::before) {
  position: absolute;
  left: 2px;
  top: 0;
  font-size: 12px;
  color: var(--vp-c-text-3);
  content: '📄';
  line-height: 1.75;
}


.vp-dt-body :deep(li > ul) {
  margin-left: 4px;
  padding-left: 0;
  border-left: 1px dotted var(--vp-c-divider);
}

.vp-dt-body :deep(code) {
  font-family: var(--vp-font-family-mono);
  font-size: 12.5px;
  background: transparent;
  padding: 0;
  color: var(--vp-c-text-1);
}

.vp-dt-body :deep(p) {
  margin: 0;
}

/* 「— 注释」:作者用 em 破折号分隔,渲染器输出 <p>名字 — 注释</p>;
   注释颜色靠 <span class="dt-note">?不做。保持纯文本,注释靠字号与颜色区分不了
   就不硬分,作者用 *斜体* 标注释时这里跟着变灰。 */
.vp-dt-body :deep(em) {
  color: var(--vp-c-text-2);
  font-style: normal;
}

@media (max-width: 639px) {
  .vp-dt-body {
    padding: 8px 10px 10px;
  }

  .vp-dt-body :deep(li) {
    font-size: 13px;
  }
}
</style>
