<script setup lang="ts">
import { computed, ref, watch } from 'vue'
import { withBase } from 'vitepress'
import { data as book } from './catalog.data'

const chapters = book.flatMap(part => part.entries).filter(e => e.lessons.length)
const total = chapters.reduce((n, e) => n + e.lessons.length, 0)
const written = chapters.reduce((n, e) => n + e.written, 0)
const environments = {
  '全部条件': [],
  '只有电脑': ['共读', '电脑'],
  '电脑 + QEMU': ['共读', '电脑', '目标系统', 'QEMU'],
  '有开发板': ['共读', '电脑', '目标系统', '开发板'],
} satisfies Record<string, string[]>
const environment = ref<keyof typeof environments>('全部条件')
const state = ref('全部小节')
const query = ref('')
const gearOnly = ref(false)
const opened = ref(new Set<string>())
const normalize = (text: string) => text.replace(/<[^>]+>/g, '').normalize('NFKC').toLowerCase().replace(/\s+/g, '')

const sections = computed(() => {
  const search = normalize(query.value)
  const allowed: string[] = environments[environment.value]
  return book.map(part => {
    const entries = part.entries.flatMap(entry => {
      if (gearOnly.value && !entry.gear) return []
      if (!part.appendix && allowed.length && !allowed.includes(entry.label)) return []
      const text = [part.title, entry.title, entry.label, entry.gear, entry.note, entry.check].join(' ')
      const matches = normalize(text).includes(search)
      const lessons = entry.lessons.filter(lesson => {
        if (state.value !== '全部小节' && lesson.done !== (state.value === '已写')) return false
        return matches || normalize(lesson.html).includes(search)
      })
      const references = entry.references.filter(html => state.value === '全部小节' && (matches || normalize(html).includes(search)))
      return lessons.length || references.length ? [{ ...entry, visible: lessons, references }] : []
    })
    return { ...part, entries }
  }).filter(part => part.entries.length)
})
const visible = computed(() => sections.value.flatMap(p => p.entries))
const count = computed(() => visible.value.reduce((n, e) => n + e.visible.length, 0))
function expand(all: boolean) {
  opened.value = new Set(all ? visible.value.map(e => e.id) : [])
}
function toggle(id: string) {
  if (!opened.value.delete(id)) opened.value.add(id)
}
function reset() {
  query.value = ''
  state.value = '全部小节'
  environment.value = '全部条件'
  gearOnly.value = false
}
watch(visible, entries => {
  expand(Boolean(query.value.trim()))
  if (entries.length) opened.value.add(entries[0].id)
}, { immediate: true })
</script>

<template>
  <main id="catalog" class="book">
    <header>
      <div>
        <div class="kicker">i.MX6ULL　/　嵌入式 Linux</div>
        <h1>教材目录与编写进度</h1>
        <p>第一次学 Linux？先读<a :href="withBase('/tutorial/linux-basics/00-course/')">第一卷的 24 章电脑练习</a>。下方单独统计 i.MX6ULL 实验课，从<a :href="withBase('/tutorial/start/00_roadmap')">一段串口记录</a>开始。</p>
        <nav class="links" aria-label="编写资料">
          <a :href="withBase('/todo/imx-forge-教程目录')">小节清单</a>
          <a :href="withBase('/todo/curriculum')">课程规划</a>
          <a :href="withBase('/todo/todo#首批教学待办')">待办总表</a>
          <a :href="withBase('/tutorial/')">现有教程</a>
        </nav>
      </div>
      <div class="meter">
        <div>全书已写 <strong>{{ written }} / {{ total }}</strong> 小节</div>
        <progress aria-label="全书小节编写进度" :max="total" :value="written" />
        <p>{{ book.filter(s => !s.appendix).length }} 篇 · {{ chapters.length }} 章，另附查阅索引</p>
      </div>
    </header>
    <p class="notice">勾选表示已有对应正文，实验结果看专题验收。编写者在 Markdown 清单里更新，网站只显示进度。</p>
    <div class="filters" role="search" aria-label="筛选教材目录">
      <input type="search" aria-label="搜章节或器件" v-model="query" placeholder="搜章节或器件，例如 AP3216C">
      <select v-model="environment" aria-label="实验条件">
        <option v-for="(_, name) in environments" :key="name">{{ name }}</option>
      </select>
      <select v-model="state" aria-label="编写进度">
        <option>全部小节</option><option>待写</option><option>已写</option>
      </select>
      <label><input v-model="gearOnly" type="checkbox">需准备器材</label>
      <button @click="reset">清除筛选</button>
    </div>
    <div class="bar">
      <span aria-live="polite">当前显示 {{ count }} 小节{{ sections.some(p => p.appendix) ? '，另有查阅索引' : '' }}</span>
      <button @click="expand(true)">展开全部</button>
      <button @click="expand(false)">收起全部</button>
    </div>
    <div v-if="!sections.length" class="empty">没有符合条件的章节。<button @click="reset">查看全部目录</button></div>
    <div v-else class="body">
      <nav class="contents" aria-label="篇目和各篇编写进度">
        <a v-for="p in sections" :key="p.id" :href="`#${p.id}`">
          <span>{{ p.title }}</span><small>{{ p.appendix ? '索引' : `${p.written}/${p.total}` }}</small>
        </a>
      </nav>
      <div class="parts">
        <section v-for="p in sections" :key="p.id" :id="p.id">
          <div class="heading">
            <h2><span>{{ p.number }}</span>{{ p.title }}</h2>
            <span v-if="!p.appendix" class="part-count">本篇已写 {{ p.written }} / {{ p.total }}</span>
          </div>
          <div class="task" v-html="p.links" />
          <details v-for="e in p.entries" :key="e.id" :open="opened.has(e.id)">
            <summary @click.prevent="toggle(e.id)">
              <span class="tag">{{ e.label }}</span>
              <span>{{ e.title }}</span>
              <small v-if="!p.appendix">{{ e.written }}/{{ e.lessons.length }}</small>
            </summary>
            <div class="inside">
              <p v-if="e.gear"><b>器材</b><span v-html="e.gear" /></p>
              <ul v-if="e.visible.length">
                <li v-for="l in e.visible" :key="l.number">
                  <span class="marker" :class="{ written: l.done }">{{ l.done ? '已写' : '待写' }}</span>
                  <span v-html="l.html" />
                </li>
              </ul>
              <ol v-else><li v-for="line in e.references" :key="line" v-html="line" /></ol>
              <p v-if="e.check" class="check"><b>动手检查</b><span v-html="e.check" /></p>
              <p v-if="e.note"><b>进展</b><span v-html="e.note" /></p>
            </div>
          </details>
          <a class="top" href="#catalog">回到筛选 ↑</a>
        </section>
      </div>
    </div>
  </main>
</template>

<style scoped>
.book {
  max-width: 1120px; margin: auto; padding: 44px 24px 72px; line-height: 1.75;
  color: var(--vp-c-text-1); overflow-wrap: anywhere; font-variant-numeric: tabular-nums;
}
header, .filters, .bar, .links, .heading { display: flex; flex-wrap: wrap; align-items: center; gap: 12px; }
header { justify-content: space-between; gap: 24px; }
header > :first-child { flex: 1 1 400px; }
.kicker, h2 span, .book :deep(a), button { color: var(--vp-c-brand-1); }
.kicker { font-size: 13px; letter-spacing: .08em; font-weight: 600; }
h1 { font-size: clamp(25px, 4vw, 36px); font-weight: 700; margin: 6px 0; line-height: 1.4; }
.links { gap: 16px; font-size: 14px; margin-top: 12px; }
.book :deep(a:hover), button:hover { text-decoration: underline; text-underline-offset: 4px; }
.book :deep(code) { font-size: .91em; color: var(--vp-c-brand-1); }
.meter { background: var(--vp-c-bg-soft); padding: 18px 24px; border-radius: 12px; flex: 0 1 312px; }
.meter strong { font-size: 24px; margin: 0 4px; }
progress { display: block; width: 100%; height: 9px; accent-color: var(--vp-c-brand-1); margin: 9px 0; }
.notice, .bar, .meter p, .task, .part-count, .top { font-size: 14px; color: var(--vp-c-text-2); }
.notice { margin: 22px 0 12px; }
.filters { padding: 14px; background: var(--vp-c-bg-soft); border-radius: 12px; font-size: 14px; }
.filters input[type=search], select {
  background: var(--vp-c-bg); color: inherit; border: 1px solid var(--vp-c-divider); border-radius: 7px;
  padding: 0 12px; min-height: 40px; min-width: 0; appearance: auto;
}
.filters input[type=search] { flex: 1 1 220px; }
label { display: flex; gap: 6px; align-items: center; cursor: pointer; }
input[type=checkbox] { appearance: auto; accent-color: var(--vp-c-brand-1); }
.book :focus-visible { outline: 2px solid var(--vp-c-brand-1); outline-offset: 2px; }
.bar { padding: 12px 0; margin-bottom: 22px; border-bottom: 1px solid var(--vp-c-divider); }
.bar span { margin-right: auto; }
button { min-height: 34px; cursor: pointer; }
.empty { padding: 36px 0; text-align: center; }
.body { display: grid; grid-template-columns: 224px minmax(0, 1fr); gap: 36px; }
.contents { position: sticky; top: 90px; align-self: start; max-height: calc(100vh - 112px); overflow: auto; }
.book .contents a { display: flex; gap: 8px; align-items: center; padding: 10px; font-size: 14px; color: inherit; border-radius: 6px; }
.contents a:hover, summary:hover { background: var(--vp-c-bg-soft); }
small { margin-left: auto; color: var(--vp-c-text-2); font-size: 13px; white-space: nowrap; }
section, .book { scroll-margin-top: 86px; }
section + section { margin-top: 30px; }
.heading { justify-content: space-between; gap: 4px; }
h2 { font-size: 21px; font-weight: 650; line-height: 1.5; }
h2 span { font-size: 16px; margin-right: 12px; }
.task { margin: 4px 0 12px; }
details { border: 1px solid var(--vp-c-divider); border-radius: 10px; margin-bottom: 8px; }
summary { display: flex; align-items: center; gap: 12px; cursor: pointer; padding: 14px 16px; font-weight: 550; border-radius: 10px; }
summary::-webkit-details-marker { display: none; }
summary::after { content: '+'; color: var(--vp-c-text-2); font: 19px var(--vp-font-family-mono); }
details[open] summary::after { content: '−'; }
.tag, .marker { flex: none; font-size: 12px; line-height: 23px; white-space: nowrap; }
.tag { color: var(--vp-c-brand-1); background: var(--vp-c-brand-soft); padding: 0 8px; border-radius: 5px; }
.inside { padding: 0 18px 14px; font-size: 15px; }
.inside p { font-size: 14px; color: var(--vp-c-text-2); }
.inside b { color: var(--vp-c-text-1); margin-right: 10px; }
ul { padding: 4px 0; }
ul li { display: flex; gap: 12px; padding: 6px 0; }
ol { list-style: decimal; padding-left: 22px; }
.marker { color: var(--vp-c-text-2); }
.written { color: var(--vp-c-green-1); font-weight: 650; }
.check { background: var(--vp-c-bg-soft); padding: 10px 12px; border-radius: 6px; margin: 8px 0; }
.top { display: block; width: fit-content; margin-left: auto; }
@media (max-width: 820px) {
  .book { padding: 24px 16px 52px; }
  .body { display: block; }
  .contents { position: static; display: flex; overflow-x: auto; margin-bottom: 18px; }
  .contents a { flex: none; background: var(--vp-c-bg-soft); margin-right: 8px; }
  .meter { flex: 1 1 100%; }
  summary { gap: 8px; padding: 12px 10px; font-size: 15px; }
  .inside { padding: 0 12px 12px; }
  .bar { margin-bottom: 10px; }
  .filters { gap: 8px; }
  .filters input[type=search] { flex-basis: 100%; }
}
</style>
