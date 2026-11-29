#!/usr/bin/env node
/**
 * 站点页面截图(验证用):起 headless Chrome,等页面 hydrate 且 .mermaid-diagram 全部
 * 渲染完(或超时),再截图。--virtual-time-budget 那套在 Vue hydration + 动态 import
 * 面前不可靠(Vue 不 mount,mermaid 永远 pending),所以用 puppeteer 等真实事件。
 *
 * 用法:
 *   node scripts/shot.mjs <url> <out.png> [width] [height] [dark]
 * 依赖 puppeteer-core,从 Tutorial_AwesomeModernCPP 借(见 PUPPETEER);没有就退出 2。
 */
import { createRequire } from 'node:module'
import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

// puppeteer 与 Chrome 的找法:环境变量 > 本仓库 node_modules > 兜底路径。
// pnpm add -D puppeteer-core 后前两个就命中。Chrome 用 puppeteer 缓存里的或系统 chromium。
const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')
const PUPPETEER_CANDIDATES = [
  process.env.PUPPETEER_CORE,
  path.join(ROOT, 'node_modules/puppeteer-core/lib/esm/puppeteer/puppeteer-core.js'),
  path.join(ROOT, 'node_modules/puppeteer-core/lib/cjs/puppeteer/puppeteer-core.js'),
  '/home/charliechen/Tutorial_AwesomeModernCPP/node_modules/.pnpm/puppeteer@25.8.0/node_modules/puppeteer/lib/puppeteer/puppeteer.js',
].filter(Boolean)
const PUPPETEER = PUPPETEER_CANDIDATES.find((p) => fs.existsSync(p))
const CHROME_CANDIDATES = [
  process.env.PUPPETEER_EXECUTABLE_PATH,
  process.env.HOME + '/.cache/puppeteer/chrome/linux-131.0.6778.204/chrome-linux64/chrome',
  '/usr/bin/chromium', '/usr/bin/chromium-browser', '/usr/bin/google-chrome',
].filter(Boolean)
const CHROME = CHROME_CANDIDATES.find((p) => fs.existsSync(p))

const [,, url, out, w = '1280', h = '1400', dark] = process.argv
if (!url || !out) { console.error('用法: shot.mjs <url> <out.png> [w] [h] [dark]'); process.exit(1) }
if (!PUPPETEER) { console.error('找不到 puppeteer-core。pnpm add -D puppeteer-core 或设 PUPPETEER_CORE'); process.exit(2) }
if (!CHROME) { console.error('找不到 Chrome。设 PUPPETEER_EXECUTABLE_PATH'); process.exit(2) }

const require = createRequire(import.meta.url)
const puppeteer = (await import(PUPPETEER)).default
const browser = await puppeteer.launch({
  executablePath: CHROME,
  headless: true,
  args: ['--no-sandbox', '--disable-dev-shm-usage', '--disable-crash-reporter', '--disable-gpu'],
})
try {
  const page = await browser.newPage()
  await page.setViewport({ width: Number(w), height: Number(h), deviceScaleFactor: 1 })
  await page.emulateMediaFeatures(dark ? [{ name: 'prefers-color-scheme', value: 'dark' }] : [])
  await page.goto(url, { waitUntil: 'networkidle0', timeout: 60_000 })
  // 等 mermaid 全部渲染完(没有图的页面直接过);这一步同时证明 Vue 已 hydrate
  await page.waitForFunction(() => {
    const all = document.querySelectorAll('.mermaid-diagram')
    return all.length === 0 || [...all].every(el => el.dataset.rendered !== 'false')
  }, { timeout: 60_000 })
  await new Promise(r => setTimeout(r, 400))
  await page.screenshot({ path: out, fullPage: false })
  const state = await page.evaluate(() => {
    const all = [...document.querySelectorAll('.mermaid-diagram')]
    return { mermaid: all.length, rendered: all.filter(e => e.dataset.rendered === 'true').length, errors: all.filter(e => e.dataset.rendered === 'error').length }
  })
  console.log(`ok ${out} ${JSON.stringify(state)}`)
} finally {
  await browser.close()
}
