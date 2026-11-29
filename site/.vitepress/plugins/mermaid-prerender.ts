import fs from 'node:fs'
import http from 'node:http'
import path from 'node:path'
import type { SiteConfig } from 'vitepress'
import { MERMAID_THEMES } from '../theme/mermaid-themes'

/**
 * Mermaid 构建期预渲染(VitePress buildEnd 钩子,所有 HTML 写完之后跑)。
 *
 * 为什么:mermaid 是客户端渲染,chunk 463 KB,DOMContentLoaded 之后还要再等
 * 动态 import + 布局才出图(实测 20Mbps 下整页 ~6s 才见图)。预渲染把 SVG
 * 直接内联进 HTML,首屏就有图,SEO 也能读到图里的文字。
 *
 * 怎么做:markdown-it 插件照旧把 ```mermaid 编成 <div class="mermaid-diagram"
 * data-mermaid="源码" data-rendered="false">;本钩子扫 dist/ 所有 .html,起
 * headless Chrome 在真页面里 import('mermaid') 调 render —— 布局依赖真实字体
 * 度量,假 DOM(linkedom/jsdom)量出来的尺寸不可信,所以必须真浏览器 —— 把 SVG
 * 塞回 div,data-rendered 改 "true"。源码留在 data-mermaid,lightbox 放大和
 * 暗色重渲染都用它。
 *
 * 客户端(mermaid-client.ts)看到 data-rendered="true" 就跳过渲染,只挂放大按钮。
 *
 * 失败策略:Chrome 起不来或渲染抛错,打 warning 后原样返回,客户端照旧渲染 ——
 * 预渲染是增强,不是构建的前置条件,CI 没 Chrome 也能出站。
 * 关掉:环境变量 MERMAID_PRERENDER=0。
 */
const CHROME_CANDIDATES = [
  process.env.PUPPETEER_EXECUTABLE_PATH,
  `${process.env.HOME}/.cache/puppeteer/chrome/linux-131.0.6778.204/chrome-linux64/chrome`,
  '/usr/bin/chromium',
  '/usr/bin/chromium-browser',
  '/usr/bin/google-chrome',
].filter(Boolean) as string[]

// 本仓库的 puppeteer-core 优先(包名 import);没有就试兜底路径。都没有就跳过预渲染。
const PUPPETEER_CANDIDATES = [
  'puppeteer-core',
  path.resolve('node_modules/puppeteer-core/lib/esm/puppeteer/puppeteer-core.js'),
  path.resolve('node_modules/puppeteer-core/lib/cjs/puppeteer/puppeteer-core.js'),
  '/home/charliechen/Tutorial_AwesomeModernCPP/node_modules/.pnpm/puppeteer@25.8.0/node_modules/puppeteer/lib/puppeteer/puppeteer.js',
]

async function loadPuppeteer(): Promise<any | null> {
  for (const spec of PUPPETEER_CANDIDATES) {
    try {
      const m = await import(/* @vite-ignore */ spec)
      return m.default ?? m
    } catch { /* 下一个 */ }
  }
  return null
}


export async function mermaidPrerender(siteConfig: SiteConfig): Promise<void> {
  if (process.env.MERMAID_PRERENDER === '0') return
  const outDir = siteConfig.outDir
  if (!outDir || !fs.existsSync(outDir)) return

  const htmls: string[] = []
  const walk = (d: string) => {
    for (const e of fs.readdirSync(d, { withFileTypes: true })) {
      const p = path.join(d, e.name)
      if (e.isDirectory()) walk(p)
      else if (e.name.endsWith('.html')) htmls.push(p)
    }
  }
  walk(outDir)
  const PENDING = /<div class="mermaid-diagram" data-mermaid="([^"]*)" data-rendered="false"><\/div>/g
  const pending = htmls.filter((f) => fs.readFileSync(f, 'utf8').includes('data-rendered="false"'))
  if (pending.length === 0) return

  const executablePath = CHROME_CANDIDATES.find((p) => fs.existsSync(p))
  const puppeteer = executablePath ? await loadPuppeteer() : null
  if (!executablePath || !puppeteer) {
    console.warn(`[mermaid-prerender] ${!executablePath ? '找不到 Chrome' : 'puppeteer-core 不可用'},跳过预渲染(客户端照常渲染)`)
    return
  }

  // 收集所有源码去重
  const sources = new Set<string>()
  for (const f of pending) {
    for (const m of fs.readFileSync(f, 'utf8').matchAll(PENDING)) sources.add(decodeURIComponent(m[1]))
  }
  const list = [...sources]

  // mermaid.core.mjs 有裸 import(ts-dedent/d3/dayjs),浏览器不能直接用;dist/mermaid.min.js
  // 是自包含 UMD,挂 window.mermaid,3.2 MB。about:blank 不能加载 file:// 脚本(跨源),
  // 起个临时 http 服务把它端出去。
  const mermaidFile = path.resolve('node_modules/mermaid/dist/mermaid.min.js')
  const server = http.createServer((_req, res) => {
    res.writeHead(200, { 'Content-Type': 'text/javascript' })
    fs.createReadStream(mermaidFile).pipe(res)
  })
  await new Promise<void>((r) => server.listen(0, '127.0.0.1', () => r()))
  const port = (server.address() as any).port
  const mermaidUrl = `http://127.0.0.1:${port}/mermaid.min.js`
  const t0 = Date.now()
  let browser: any
  try {
    browser = await puppeteer.launch({
      executablePath, headless: true,
      args: ['--no-sandbox', '--disable-dev-shm-usage', '--disable-gpu', '--disable-crash-reporter', '--allow-file-access-from-files'],
    })
    const page = await browser.newPage()
    await page.goto('about:blank')
    // about:blank 没有站点字体,中文度量跟页面上不一致,节点框会裁字。把站点正文的
    // 字体栈写进页面 body,让 mermaid 量到的是真实宽度。
    // 节点 label 的内边距要在渲染前就在页面里:mermaid 按 label 实际盒高画 rect,
    // 渲染后再加 CSS 不改 rect 尺寸,多行 CJK 会压到下边框。
    await page.evaluate((font) => {
      document.body.style.fontFamily = font
      const st = document.createElement('style')
      st.textContent = '.nodeLabel{padding:6px 10px;line-height:1.45} .edgeLabel{padding:2px 6px;line-height:1.45}'
      document.head.appendChild(st)
    }, MERMAID_THEMES.light.fontFamily)
    await page.addScriptTag({ url: mermaidUrl })
    const svgs: string[] = await page.evaluate(async ({ srcs, theme }) => {
      const m = (window as any).mermaid
      m.initialize({ startOnLoad: false, securityLevel: 'loose', theme: 'base', themeVariables: theme,
        flowchart: { htmlLabels: true, nodeSpacing: 50, rankSpacing: 50, padding: 15 } })
      const out: string[] = []
      for (let i = 0; i < srcs.length; i++) {
        try { out.push((await m.render(`pre-${i}`, srcs[i])).svg) }
        catch (e) { out.push(''); console.error('[mermaid-prerender] render fail:', String(e).slice(0, 160)) }
      }
      return out
    }, { srcs: list, theme: MERMAID_THEMES.light })
    const bySrc = new Map(list.map((s, i) => [s, svgs[i] ?? '']))

    let filled = 0, failed = 0
    for (const f of pending) {
      let html = fs.readFileSync(f, 'utf8')
      html = html.replace(PENDING, (whole, enc) => {
        const svg = bySrc.get(decodeURIComponent(enc)) ?? ''
        if (!svg) { failed++; return whole }
        filled++
        return `<div class="mermaid-diagram" data-mermaid="${enc}" data-rendered="true" data-theme="light">${svg}</div>`
      })
      fs.writeFileSync(f, html)
    }
    console.log(`[mermaid-prerender] ${pending.length} 页 / ${list.length} 张图(去重),回填 ${filled},失败 ${failed},${((Date.now() - t0) / 1000).toFixed(1)}s`)
  } catch (e) {
    console.warn(`[mermaid-prerender] 预渲染失败,客户端照常渲染:${(e as Error).message}`)
  } finally {
    await browser?.close().catch(() => {})
    await new Promise<void>((r) => server.close(() => r()))
  }
}
