<script setup lang="ts">
import { withBase } from 'vitepress'
import type { HomeSectionItem } from '../../config/schema'

// 首页七个学习分区:一行一个分区,编号 + 名称 + 一句话 + 篇数。
// 原来的 9 张同重特性卡看不出主次,这里换成清单式:扫一眼就知道全站有哪些分区。
defineProps<{ sections: HomeSectionItem[] }>()
</script>

<template>
  <section v-if="sections?.length" class="home-sections">
    <div class="home-sections__head">
      <h2 class="home-sections__title">七个学习分区</h2>
      <p class="home-sections__sub">按「你现在想解决什么」分，不按目录结构。</p>
    </div>

    <a
      v-for="s in sections"
      :key="s.no"
      class="home-section"
      :href="withBase(s.link)"
    >
      <span class="home-section__no">{{ s.no }}</span>
      <span class="home-section__main">
        <span class="home-section__name">{{ s.title }}</span>
        <span class="home-section__desc">{{ s.desc }}</span>
      </span>
      <span class="home-section__count">{{ s.count }}</span>
      <span class="home-section__arrow" aria-hidden="true">→</span>
    </a>
  </section>
</template>

<style scoped>
.home-sections {
  max-width: 1152px;
  margin: 40px auto 8px;
  padding: 0 24px;
}

.home-sections__head {
  display: flex;
  align-items: baseline;
  justify-content: space-between;
  gap: 12px;
  margin-bottom: 14px;
}

.home-sections__title {
  margin: 0;
  font-size: 22px;
  font-weight: 700;
  line-height: 1.4;
  color: var(--vp-c-text-1);
}

.home-sections__sub {
  margin: 0;
  font-size: 13px;
  line-height: 1.6;
  color: var(--vp-c-text-3);
}

.home-section {
  display: grid;
  grid-template-columns: 42px minmax(0, 1fr) auto 20px;
  align-items: center;
  gap: 14px;
  padding: 14px 16px;
  border-bottom: 1px solid var(--vp-c-divider);
  text-decoration: none !important;
  transition: background 0.25s ease, padding-left 0.25s ease;
}

.home-section:first-of-type {
  border-top: 1px solid var(--vp-c-divider);
}

.home-section:hover {
  padding-left: 22px;
  background: var(--vp-c-bg-soft);
}

.home-section__no {
  font-variant-numeric: tabular-nums;
  font-size: 13px;
  font-weight: 700;
  letter-spacing: 0.04em;
  color: var(--vp-c-text-3);
}

.home-section__main {
  display: flex;
  align-items: baseline;
  gap: 12px;
  min-width: 0;
}

.home-section__name {
  flex-shrink: 0;
  font-size: 16px;
  font-weight: 700;
  line-height: 1.5;
  color: var(--vp-c-text-1);
  transition: color 0.25s ease;
}

.home-section:hover .home-section__name {
  color: var(--vp-c-brand-1);
}

.home-section__desc {
  overflow: hidden;
  font-size: 13px;
  line-height: 1.5;
  color: var(--vp-c-text-2);
  text-overflow: ellipsis;
  white-space: nowrap;
}

.home-section__count {
  font-size: 12.5px;
  font-variant-numeric: tabular-nums;
  color: var(--vp-c-text-3);
  white-space: nowrap;
}

.home-section__arrow {
  font-size: 14px;
  color: var(--vp-c-text-3);
  transition: color 0.25s ease, transform 0.25s ease;
}

.home-section:hover .home-section__arrow {
  color: var(--vp-c-brand-1);
  transform: translateX(3px);
}

@media (max-width: 767px) {
  .home-sections {
    padding: 0 16px;
    margin-top: 28px;
  }
  .home-sections__head {
    display: block;
  }
  .home-sections__title {
    font-size: 19px;
    margin-bottom: 4px;
  }
  .home-section {
    grid-template-columns: 30px minmax(0, 1fr) 16px;
    gap: 10px;
    padding: 12px 4px;
  }
  .home-section:hover {
    padding-left: 4px;
  }
  .home-section__main {
    display: block;
  }
  .home-section__name {
    display: block;
    font-size: 15px;
  }
  .home-section__desc {
    display: block;
    white-space: normal;
    font-size: 12.5px;
    margin-top: 2px;
  }
  .home-section__count {
    display: none;
  }
}

@media (prefers-reduced-motion: reduce) {
  .home-section,
  .home-section__name,
  .home-section__arrow {
    transition: none;
  }
}
</style>
