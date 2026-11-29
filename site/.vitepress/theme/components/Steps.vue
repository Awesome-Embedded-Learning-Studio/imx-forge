<script setup lang="ts">
import { computed, onMounted, ref } from 'vue'

/**
 * Steps 步骤条:横向一排「序号 + 标题 + 说明」,节点间细线相连;手机自动变竖向。
 * 数据从默认 slot 里的 <li> 文本切出来:「标题 | 说明 | 标记」。
 * 标记:locked = 芯片内固化/用户碰不到,虚线圆点加锁;output = 产物,实心圆点。
 *
 * 容器里是普通 Markdown 列表,GitHub / pandoc 读到的就是列表;本组件只加排版。
 */
interface Step {
  title: string
  desc: string
  /** locked = 用户碰不到;output = 产物;opt = 可选步骤(--release 这种) */
  flag: '' | 'locked' | 'output' | 'opt'
}

const props = defineProps<{ title?: string }>()

const root = ref<HTMLElement | null>(null)
const steps = ref<Step[]>([])

function parse(text: string): Step {
  const parts = text.split('|').map((s) => s.trim())
  const raw = (parts[2] ?? '') as Step['flag']
  return {
    title: parts[0] ?? '',
    desc: parts[1] ?? '',
    flag: raw === 'locked' || raw === 'output' || raw === 'opt' ? raw : '',
  }
}

onMounted(() => {
  const lis = root.value?.querySelectorAll<HTMLLIElement>('.vp-steps-list li') ?? []
  steps.value = Array.from(lis).map((li) => parse(li.textContent ?? ''))
})

const count = computed(() => steps.value.length)
// 超过 5 步横向挤成一排,每步不到 100px,说明文字折成竖条。改成两行网格:
// 列数 = ceil(n/2),前半在上行后半在下行,连接线断在行尾——步骤条不是流程图,
// 读的是「顺序 + 一句话」,断了线不影响理解。
const cols = computed(() => (count.value > 5 ? Math.ceil(count.value / 2) : count.value))
</script>

<template>
  <figure ref="root" class="vp-steps">
    <figcaption v-if="title" class="vp-steps-title">{{ title }}</figcaption>

    <!-- 渲染期从 slot 读文本;SSR 阶段 steps 为空,列表原样显示,hydration 后替换成步骤条 -->
    <ol v-if="count" class="vp-steps-track" :class="{ 'vp-steps-track--wrap': count > 5 }" :style="{ '--n': cols }">
      <li
        v-for="(s, i) in steps"
        :key="i"
        class="vp-step"
        :class="[s.flag ? `vp-step--${s.flag}` : '']"
      >
        <div class="vp-step-dot">
          <svg v-if="s.flag === 'locked'" class="vp-step-icon" viewBox="0 0 24 24" width="12" height="12" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
            <rect x="5" y="11" width="14" height="10" rx="2" />
            <path d="M8 11V7a4 4 0 0 1 8 0v4" />
          </svg>
          <svg v-else-if="s.flag === 'opt'" class="vp-step-icon" viewBox="0 0 24 24" width="12" height="12" fill="none" stroke="currentColor" stroke-width="2.2" stroke-linecap="round" aria-hidden="true">
            <path d="M5 12h14" />
          </svg>
          <span v-else>{{ i + 1 }}</span>
        </div>
        <div class="vp-step-body">
          <span class="vp-step-name">{{ s.title }}</span>
          <span v-if="s.desc" class="vp-step-desc">{{ s.desc }}</span>
        </div>
      </li>
    </ol>

    <!-- 原始列表:hydration 前显示,之后 v-if 切到步骤条;屏幕阅读器与无 JS 环境读这个 -->
    <div class="vp-steps-list" :class="{ 'vp-steps-list--hidden': count }">
      <slot />
    </div>
  </figure>
</template>

<style scoped>
.vp-steps {
  margin: 24px 0;
  padding: 0;
}

.vp-steps-title {
  font-size: 14px;
  font-weight: 600;
  color: var(--vp-c-text-2);
  margin-bottom: 14px;
  letter-spacing: 0.02em;
}

.vp-steps-list--hidden {
  display: none;
}

/* ── 轨道:横向等分,圆点在上文字在下 ── */
.vp-steps-track {
  display: grid;
  grid-template-columns: repeat(var(--n), 1fr);
  gap: 0;
  margin: 0;
  padding: 0;
  list-style: none;
}

.vp-steps-track--wrap {
  row-gap: 28px;
}

/* 两行时,每行第一个节点不画左连线 */
.vp-steps-track--wrap .vp-step:nth-child(var(--n) + 1)::before {
  display: none;
}

/* 两行左对齐,行尾空格留白:grid 做不到单行居中,硬做会把布局搞复杂;
   步骤条读的是顺序,左对齐不影响理解。 */

.vp-step {
  position: relative;
  display: flex;
  flex-direction: column;
  align-items: center;
  text-align: center;
  padding: 0 14px;
  min-width: 0;
}

/* 连接线:每个节点(除第一个)向左画一条,落在圆点的中线高度 */
.vp-step + .vp-step::before {
  content: '';
  position: absolute;
  top: 15px;
  right: calc(50% + 17px);
  left: calc(-50% + 17px);
  height: 1px;
  background: var(--vp-c-divider);
}

.vp-step-dot {
  position: relative;
  z-index: 1;
  display: flex;
  align-items: center;
  justify-content: center;
  width: 32px;
  height: 32px;
  border-radius: 50%;
  font-size: 13px;
  font-weight: 600;
  font-variant-numeric: tabular-nums;
  color: var(--vp-c-brand-1);
  background: var(--vp-c-bg);
  border: 1.5px solid var(--vp-c-brand-1);
  transition: background 0.25s, color 0.25s;
}

.vp-step:hover .vp-step-dot {
  background: var(--vp-c-brand-1);
  color: var(--vp-c-bg);
}

.vp-step--locked .vp-step-dot {
  border-style: dashed;
  border-color: var(--vp-c-text-3);
  color: var(--vp-c-text-2);
}

.vp-step--output .vp-step-dot {
  background: var(--vp-c-brand-1);
  color: var(--vp-c-bg);
}

.vp-step--opt .vp-step-dot {
  border-style: dashed;
  color: var(--vp-c-text-2);
}

.vp-step--opt .vp-step-name {
  color: var(--vp-c-text-2);
}

.vp-step--opt .vp-step-name::after {
  content: '（可选）';
  font-weight: 400;
  font-size: 11px;
  color: var(--vp-c-text-3);
}

.vp-step-icon {
  display: block;
}

.vp-step-body {
  display: flex;
  flex-direction: column;
  gap: 3px;
  margin-top: 10px;
  max-width: 200px;
}

.vp-step-name {
  font-size: 14px;
  font-weight: 600;
  color: var(--vp-c-text-1);
  line-height: 1.4;
  overflow-wrap: break-word;
}

.vp-step-desc {
  font-size: 12.5px;
  color: var(--vp-c-text-2);
  line-height: 1.55;
}

.vp-step-desc :deep(code) {
  font-size: 11.5px;
  /* 优先在下划线、点、斜杠处断,实在放不下再任意断 */
  white-space: normal;
  /* 不设 overflow-wrap: anywhere —— 那会在任意字符处断开,review_driver.sh 被劈成两半。
     默认行为是整体当一个断行单位,放不下就整个挪到下一行;超长路径例外,用 anywhere。 */
  overflow-wrap: anywhere;
  word-break: keep-all;
  padding: 1px 5px;
}

.vp-step--locked .vp-step-name {
  color: var(--vp-c-text-2);
}

/* ── 窄屏:竖向,圆点在左文字在右 ── */
@media (max-width: 767px) {
  .vp-steps-track,
  .vp-steps-track--wrap {
    grid-template-columns: 1fr;
    row-gap: 0;
  }

  .vp-step {
    flex-direction: row;
    align-items: flex-start;
    text-align: left;
    padding: 0 0 18px 0;
  }

  .vp-step:last-child {
    padding-bottom: 0;
  }

  .vp-step + .vp-step::before,
  .vp-step::after {
    content: '';
    position: absolute;
    left: 15.5px;
    width: 1px;
    background: var(--vp-c-divider);
  }

  /* 竖向连接线:从上一个圆点底部到这一个圆点顶部 */
  .vp-step:not(:first-child)::before {
    top: -18px;
    height: 18px;
  }

  .vp-step:not(:last-child)::after {
    top: 32px;
    bottom: 0;
  }

  .vp-step-dot {
    flex: none;
    width: 32px;
    height: 32px;
  }

  .vp-step-body {
    margin: 5px 0 0 12px;
    max-width: none;
  }
}
</style>
