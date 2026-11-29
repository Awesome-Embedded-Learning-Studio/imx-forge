import { onMounted } from 'vue'
import { subscribeAfterRouteChange } from './router-hooks'
import { openMermaidLightbox } from './mermaid-lightbox'
import { MERMAID_THEMES } from './mermaid-themes'

// Mermaid 双轨渲染:
//   build 期 —— mermaid-prerender.ts 在 buildEnd 起 headless Chrome 把所有图渲染成
//               SVG 内联进 HTML(data-rendered="true" data-theme="light"),首屏即有图,
//               SEO 能读到图里的文字。
//   客户端 —— 看到已预渲染就跳过渲染,只挂放大按钮;暗色模式切换或 SPA 跳到没预渲染
//               的页面时,才动态 import mermaid 补渲染。chunk 463 KB 只在这些时刻加载。
//
// SSR 安全:所有 DOM 操作都在 onMounted / 路由切换 / MutationObserver 回调里,
// SSR 期永不触发。config 里另有 vite.ssr.external:['mermaid'] 让构建不卡。

interface MermaidApi {
  initialize: (config: Record<string, unknown>) => void
  render: (id: string, text: string) => Promise<{ svg: string; bindFunctions?: (el: Element) => void }>
}

let mermaidPromise: Promise<MermaidApi> | null = null
let initializedFor: 'light' | 'dark' | null = null

function loadMermaid(): Promise<MermaidApi> {
  if (mermaidPromise) return mermaidPromise
  mermaidPromise = import('mermaid').then((mod) => {
    const api = (mod as { default?: MermaidApi }).default ?? (mod as unknown as MermaidApi)
    return api
  })
  return mermaidPromise
}

// mermaid 的 initialize 只认第一次,主题切换要重新 initialize —— 实测 10.x 重复调用
// 会覆盖 themeVariables,所以按当前主题初始化,切了就再调一次。
function initMermaid(api: MermaidApi, theme: 'light' | 'dark') {
  api.initialize({
    startOnLoad: false,
    securityLevel: 'loose',
    theme: 'base',
    themeVariables: MERMAID_THEMES[theme],
    flowchart: {
      htmlLabels: true,
      nodeSpacing: 50,
      rankSpacing: 50,
      padding: 15,
    },
  })
  initializedFor = theme
}

function currentTheme(): 'light' | 'dark' {
  return typeof document !== 'undefined' && document.documentElement.classList.contains('dark') ? 'dark' : 'light'
}

async function renderMermaidDiagrams(): Promise<void> {
  if (typeof window === 'undefined') return
  const theme = currentTheme()
  const nodes = Array.from(document.querySelectorAll<HTMLElement>('.mermaid-diagram'))

  // 已预渲染且主题对得上的:只挂按钮
  const ready = nodes.filter((el) => el.dataset.rendered === 'true' && el.dataset.theme === theme)
  for (const el of ready) attachMaximize(el)
  // 要渲染的:没预渲染的,或主题变了的
  const todo = nodes.filter((el) => !ready.includes(el))
  if (todo.length === 0) return

  const api = await loadMermaid()
  if (initializedFor !== theme) initMermaid(api, theme)

  for (let i = 0; i < todo.length; i++) {
    const el = todo[i]
    const raw = el.dataset.mermaid
    if (!raw) continue
    const source = decodeURIComponent(raw)
    const id = `mermaid-${Date.now()}-${i}-${Math.random().toString(36).slice(2, 8)}`
    try {
      const { svg } = await api.render(id, source)
      el.innerHTML = svg
      el.dataset.rendered = 'true'
      el.dataset.theme = theme
      attachMaximize(el)
    } catch {
      el.dataset.rendered = 'error'
      el.innerHTML = `<pre class="mermaid-error">${escapeHtml(source)}</pre>`
    }
  }
}

function escapeHtml(s: string) {
  return s.replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;')
    .replaceAll('"', '&quot;').replaceAll("'", '&#39;')
}

// ── maximize 按钮:每张图都挂(跟 GitHub 一样,所有图都可缩放),点开进全屏模态 ──

const MAXIMIZE_ICON =
  '<svg viewBox="0 0 24 24" width="15" height="15" fill="none" stroke="currentColor" ' +
  'stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">' +
  '<polyline points="15 3 21 3 21 9"/><polyline points="9 21 3 21 3 15"/>' +
  '<line x1="21" y1="3" x2="14" y2="10"/><line x1="3" y1="21" x2="10" y2="14"/></svg>'

function attachMaximize(el: HTMLElement, source?: string) {
  const svg = el.querySelector('svg')
  if (!svg || el.querySelector('.mermaid-maximize-btn')) return
  el.classList.add('mermaid-diagram--zoomable')
  const src = source ?? (el.dataset.mermaid ? decodeURIComponent(el.dataset.mermaid) : '')

  const btn = document.createElement('button')
  btn.type = 'button'
  btn.className = 'mermaid-maximize-btn'
  btn.setAttribute('aria-label', '放大查看图表')
  btn.title = '放大查看图表'
  btn.innerHTML = MAXIMIZE_ICON
  btn.addEventListener('click', () => {
    openMermaidLightbox({ svg, source: src, trigger: btn })
  })
  el.appendChild(btn)
}

let observer: MutationObserver | null = null

export function setupMermaid() {
  // 用订阅器而非直接赋值 router.onAfterRouteChange:后者是单值属性,
  // 会被 ReadingProgress 等组件覆盖,导致 SPA 跳转后 mermaid 不渲染。
  onMounted(() => {
    renderMermaidDiagrams().catch((e) => console.error('[mermaid] onMounted 渲染失败', e))
    // 暗色切换:html.dark 的 class 变化 → 全部图按新主题重渲染。
    // 预渲染的 light 版图在 dark 下紫底亮字扎眼,必须重画;这是预渲染的代价。
    if (!observer) {
      observer = new MutationObserver(() => {
        renderMermaidDiagrams().catch((e) => console.error('[mermaid] 主题切换重渲染失败', e))
      })
      observer.observe(document.documentElement, { attributes: true, attributeFilter: ['class'] })
    }
  })
  subscribeAfterRouteChange(() => renderMermaidDiagrams().catch((e) => console.error('[mermaid] 路由切换渲染失败', e)))
}
