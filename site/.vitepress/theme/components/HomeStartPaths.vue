<script setup lang="ts">
import { withBase } from 'vitepress'
import type { HomeStartPath } from '../../config/schema'

// 首页「从哪开始」:三张大卡按读者手上的条件分流,替代原来 9 张同重特性卡里的前排。
// 数据来自 project.config.ts 的 homeStartPaths(由 paths prop 注入),纯 HTML/CSS。
defineProps<{ paths: HomeStartPath[] }>()
</script>

<template>
  <section v-if="paths?.length" class="home-paths">
    <div class="home-paths__head">
      <h2 class="home-paths__title">从哪开始</h2>
      <p class="home-paths__sub">按你手上的条件选一条，不用从头啃到尾。</p>
    </div>

    <div class="home-paths__grid">
      <a
        v-for="p in paths"
        :key="p.title"
        class="home-path"
        :href="withBase(p.link)"
      >
        <span class="home-path__tag">{{ p.tag }}</span>
        <h3 class="home-path__title">{{ p.title }}</h3>
        <p class="home-path__desc">{{ p.desc }}</p>
        <span class="home-path__cta">
          {{ p.cta }}
          <svg
            xmlns="http://www.w3.org/2000/svg"
            width="14"
            height="14"
            viewBox="0 0 24 24"
            fill="none"
            stroke="currentColor"
            stroke-width="2"
            stroke-linecap="round"
            stroke-linejoin="round"
            aria-hidden="true"
          ><path d="M5 12h14M12 5l7 7-7 7" /></svg>
        </span>
      </a>
    </div>
  </section>
</template>

<style scoped>
.home-paths {
  max-width: 1152px;
  margin: 8px auto 8px;
  padding: 0 24px;
}

.home-paths__head {
  margin-bottom: 18px;
}

.home-paths__title {
  margin: 0 0 6px;
  font-size: 22px;
  font-weight: 700;
  line-height: 1.4;
  color: var(--vp-c-text-1);
}

.home-paths__sub {
  margin: 0;
  font-size: 14px;
  line-height: 1.6;
  color: var(--vp-c-text-2);
}

.home-paths__grid {
  display: grid;
  grid-template-columns: repeat(3, minmax(0, 1fr));
  gap: 16px;
}

.home-path {
  position: relative;
  display: flex;
  flex-direction: column;
  padding: 22px 22px 18px;
  border: 1px solid var(--vp-c-divider);
  border-radius: 14px;
  background: var(--vp-c-bg);
  box-shadow: 0 1px 3px rgba(0, 0, 0, 0.04), 0 1px 2px rgba(0, 0, 0, 0.06);
  text-decoration: none !important;
  transition: border-color 0.35s ease, box-shadow 0.35s ease, transform 0.35s ease;
}

.home-path::before {
  content: '';
  position: absolute;
  left: 0;
  top: 14px;
  bottom: 14px;
  width: 3px;
  border-radius: 0 3px 3px 0;
  background: var(--vp-c-brand-1);
  opacity: 0.35;
  transition: opacity 0.35s ease;
}

.home-path:hover {
  border-color: var(--vp-c-brand-1);
  box-shadow: 0 10px 28px rgba(0, 0, 0, 0.08), 0 3px 8px rgba(0, 0, 0, 0.04);
  transform: translateY(-3px);
}

.home-path:hover::before {
  opacity: 1;
}

.home-path__tag {
  align-self: flex-start;
  margin-bottom: 12px;
  padding: 3px 10px;
  border-radius: 999px;
  background: var(--vp-c-brand-soft);
  color: var(--vp-c-brand-1);
  font-size: 12px;
  font-weight: 600;
  line-height: 1.5;
}

.home-path__title {
  margin: 0 0 8px;
  font-size: 18px;
  font-weight: 700;
  line-height: 1.4;
  color: var(--vp-c-text-1);
}

.home-path__desc {
  flex: 1;
  margin: 0 0 16px;
  font-size: 13.5px;
  line-height: 1.7;
  color: var(--vp-c-text-2);
}

.home-path__cta {
  display: inline-flex;
  align-items: center;
  gap: 5px;
  font-size: 13.5px;
  font-weight: 600;
  color: var(--vp-c-brand-1);
}

.home-path__cta svg {
  transition: transform 0.25s ease;
}

.home-path:hover .home-path__cta svg {
  transform: translateX(3px);
}

@media (max-width: 767px) {
  .home-paths {
    padding: 0 16px;
  }
  .home-paths__grid {
    grid-template-columns: 1fr;
    gap: 12px;
  }
  .home-paths__title {
    font-size: 19px;
  }
}

@media (prefers-reduced-motion: reduce) {
  .home-path,
  .home-path__cta svg {
    transition: none;
  }
}
</style>
