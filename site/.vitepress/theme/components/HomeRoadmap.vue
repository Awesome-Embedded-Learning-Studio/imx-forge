<script setup lang="ts">
import { computed, ref } from 'vue'
import { withBase } from 'vitepress'
import type { HomeRoadmapConfig, RoadmapStatus } from '../../config/schema'

// 首页「学习路线图」:默认只露前 4 个阶段,其余收起来。
// 原来 7 个阶段全展开占 864px,把后面的社区入口顶到很下面;现在先给主线,
// 想看全的再点开。数据来自 project.config.ts 的 homeRoadmap(由 prop 注入)。
const props = defineProps<{ roadmap: HomeRoadmapConfig }>()

const COLLAPSED_COUNT = 4
const expanded = ref(false)

const hiddenCount = computed(() =>
  Math.max(0, props.roadmap.stages.length - COLLAPSED_COUNT),
)

const visibleStages = computed(() =>
  expanded.value
    ? props.roadmap.stages
    : props.roadmap.stages.slice(0, COLLAPSED_COUNT),
)

const statusMeta: Record<RoadmapStatus, { mark: string; label: string; cls: string }> = {
  done:      { mark: '✓', label: '已完成',   cls: 'rm-chip--done' },
  reviewing: { mark: '✦', label: '撰写中', cls: 'rm-chip--doing' },
  planned:   { mark: '◇', label: '规划中',   cls: 'rm-chip--todo' },
}
</script>

<template>
  <section id="roadmap" class="home-roadmap">
    <div class="home-roadmap__card">
      <div class="home-roadmap__head">
        <h2 class="home-roadmap__title">{{ roadmap.title ?? '学习路线图' }}</h2>
        <span class="home-roadmap__count">{{ roadmap.stages.length }} 个阶段</span>
      </div>

      <div class="home-roadmap__stages">
        <a
          v-for="s in visibleStages"
          :key="s.dir || s.no"
          class="rm-stage"
          :class="`rm-stage--${s.status}`"
          :href="withBase(s.link)"
        >
          <div class="rm-stage__head">
            <span class="rm-stage__no">{{ s.no }}</span>
            <span
              class="rm-stage__badge"
              :class="statusMeta[s.status].cls"
            >
              <span class="rm-stage__badge-mark">{{ statusMeta[s.status].mark }}</span>
              {{ statusMeta[s.status].label }}
            </span>
          </div>
          <h3 class="rm-stage__name">{{ s.name }}</h3>
          <p class="rm-stage__desc">{{ s.desc }}</p>
        </a>
      </div>

      <button
        v-if="hiddenCount"
        type="button"
        class="home-roadmap__toggle"
        :aria-expanded="expanded"
        @click="expanded = !expanded"
      >
        {{ expanded ? '收起，只看主线' : `展开其余 ${hiddenCount} 个阶段` }}
        <span class="home-roadmap__toggle-arrow" :class="{ up: expanded }" aria-hidden="true">▾</span>
      </button>

      <p v-if="roadmap.next" class="home-roadmap__next">{{ roadmap.next }}</p>
    </div>
  </section>
</template>

<style scoped>
.home-roadmap {
  max-width: 1152px;
  margin: 24px auto 0;
  padding: 0 24px;
  scroll-margin-top: 80px;
}

.home-roadmap__card {
  padding: 24px 28px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 14px;
  background-color: var(--vp-c-bg);
  box-shadow:
    0 1px 3px rgba(0, 0, 0, 0.04),
    0 1px 2px rgba(0, 0, 0, 0.06);
}

.dark .home-roadmap__card {
  background-color: var(--vp-c-bg-elv);
  border-color: var(--vp-c-border);
  box-shadow:
    0 1px 3px rgba(0, 0, 0, 0.2),
    0 1px 2px rgba(0, 0, 0, 0.15);
}

.home-roadmap__head {
  display: flex;
  align-items: baseline;
  justify-content: space-between;
  gap: 12px;
  margin-bottom: 16px;
}

.home-roadmap__title {
  margin: 0;
  font-size: 20px;
  font-weight: 700;
  line-height: 1.4;
  color: var(--vp-c-text-1);
}

.home-roadmap__count {
  font-size: 12.5px;
  color: var(--vp-c-text-3);
}

/* ── Stage cards ────────────────────────────── */
.home-roadmap__stages {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
  gap: 12px;
}

.rm-stage {
  display: flex;
  flex-direction: column;
  gap: 6px;
  padding: 16px 18px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 12px;
  background: var(--vp-c-bg);
  text-decoration: none !important;
  color: var(--vp-c-text-1) !important;
  transition: border-color 0.35s ease,
              box-shadow 0.35s ease,
              transform 0.35s ease;
}

.rm-stage:hover {
  border-color: var(--vp-c-brand-1);
  box-shadow: 0 10px 28px rgba(0, 0, 0, 0.1),
              0 4px 8px rgba(0, 0, 0, 0.06);
  transform: translateY(-3px);
}

.rm-stage__head {
  display: flex;
  align-items: center;
  justify-content: space-between;
  gap: 8px;
}

.rm-stage__no {
  font-size: 12px;
  font-weight: 700;
  letter-spacing: 0.06em;
  color: var(--vp-c-text-3);
  text-transform: uppercase;
}

.rm-stage__badge {
  display: inline-flex;
  align-items: center;
  gap: 5px;
  padding: 3px 10px;
  border-radius: 999px;
  border: 1px solid var(--vp-c-divider);
  background: var(--vp-c-bg-soft);
  font-size: 11.5px;
  font-weight: 600;
  line-height: 1;
  color: var(--vp-c-text-2);
}

.rm-stage__badge-mark { color: var(--vp-c-text-3); }
.rm-stage--done .rm-stage__badge-mark { color: var(--vp-c-green-1); }
.rm-stage--reviewing .rm-stage__badge-mark { color: #ffc107; }
.rm-stage--planned .rm-stage__badge-mark { color: var(--vp-c-text-3); }

.rm-stage__name {
  margin: 0;
  font-size: 16px;
  font-weight: 700;
  line-height: 1.4;
  color: var(--vp-c-text-1);
}

.rm-stage:hover .rm-stage__name {
  color: var(--vp-c-brand-1);
}

.rm-stage__desc {
  margin: 0;
  font-size: 13px;
  line-height: 1.65;
  color: var(--vp-c-text-2);
  flex: 1;
}

/* ── 展开 / 收起 ─────────────────────────────── */
.home-roadmap__toggle {
  display: inline-flex;
  align-items: center;
  gap: 6px;
  margin-top: 14px;
  padding: 7px 16px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 999px;
  background: var(--vp-c-bg-soft);
  color: var(--vp-c-text-2);
  font-size: 13px;
  font-weight: 500;
  line-height: 1;
  transition: border-color 0.25s ease, color 0.25s ease;
}

.home-roadmap__toggle:hover {
  border-color: var(--vp-c-brand-1);
  color: var(--vp-c-brand-1);
}

.home-roadmap__toggle-arrow {
  font-size: 11px;
  transition: transform 0.25s ease;
}

.home-roadmap__toggle-arrow.up {
  transform: rotate(180deg);
}

.home-roadmap__next {
  margin: 16px 0 0;
  padding-top: 14px;
  border-top: 1px solid var(--vp-c-divider);
  font-size: 13px;
  line-height: 1.7;
  color: var(--vp-c-text-2);
}

@media (max-width: 767px) {
  .home-roadmap { padding: 0 16px; margin-top: 20px; }
  .home-roadmap__card { padding: 20px 16px; }
  .home-roadmap__title { font-size: 18px; }
  .home-roadmap__stages { grid-template-columns: 1fr; }
  .rm-stage__name { font-size: 15px; }
}

@media (prefers-reduced-motion: reduce) {
  .rm-stage,
  .home-roadmap__toggle-arrow {
    transition: none;
  }
}
</style>
