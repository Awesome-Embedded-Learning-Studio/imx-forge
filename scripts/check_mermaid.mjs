#!/usr/bin/env mjs
/**
 * 校验 document/ 下所有 ```mermaid 块的语法。
 *
 * 为什么要这个:mermaid 在站点上是客户端渲染,`vitepress build` 不校验图语法,
 * 写错了要到浏览器里才看到一片空白。这里给 mermaid 一个 linkedom 假 DOM,
 * 在 node 里跑 mermaid.parse,把语法错误拦在构建前。
 *
 * 用法:
 *   node scripts/check_mermaid.mjs                 # 全量
 *   node scripts/check_mermaid.mjs <文件或目录>...  # 只查指定的
 *   node scripts/check_mermaid.mjs --quiet         # 只报错误,不报通过数
 *
 * 依赖 linkedom(从 Tutorial_AwesomeModernCPP 借的路径,见 LINKEDOM);
 * 找不到就跳过校验并提示,不阻断。
 */
import fs from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')
// linkedom 只是给 mermaid.parse 一个最小 DOM 垫片。找法:环境变量 > 本仓库 node_modules > 兜底路径。
// pnpm add -D linkedom 装到本仓库后,前两个就命中,不用管兜底。
const LINKEDOM_CANDIDATES = [
  process.env.LINKEDOM_PATH,
  path.join(ROOT, 'node_modules/linkedom/esm/index.js'),
  '/home/charliechen/Tutorial_AwesomeModernCPP/node_modules/linkedom/esm/index.js',
].filter(Boolean)
const LINKEDOM = LINKEDOM_CANDIDATES.find((p) => fs.existsSync(p))

const args = process.argv.slice(2)
const quiet = args.includes('--quiet')
const targets = args.filter(a => !a.startsWith('--'))
const files = []
for (const t of targets.length ? targets : ['document']) {
  const p = path.resolve(ROOT, t)
  if (!fs.existsSync(p)) { console.error(`不存在: ${t}`); process.exit(2) }
  if (fs.statSync(p).isDirectory()) {
    const walk = d => { for (const e of fs.readdirSync(d, { withFileTypes: true })) {
      const f = path.join(d, e.name)
      if (e.isDirectory()) { if (e.name !== 'node_modules') walk(f) }
      else if (f.endsWith('.md')) files.push(f)
    } }
    walk(p)
  } else files.push(p)
}

if (!LINKEDOM) {
  console.error('跳过:找不到 linkedom(mermaid.parse 需要 DOM 垫片)。')
  console.error('  pnpm add -D linkedom  或设 LINKEDOM_PATH 指向它的 esm/index.js')
  process.exit(0)
}

const { parseHTML } = await import(LINKEDOM)
const { window, document } = parseHTML('<!DOCTYPE html><html><body></body></html>')
globalThis.window = window
globalThis.document = document
globalThis.DOMPurify = { sanitize: s => s, addHook() {}, removeHook() {} }
const mermaid = (await import(path.join(ROOT, 'node_modules/mermaid/dist/mermaid.esm.min.mjs'))).default
mermaid.initialize({ startOnLoad: false })

const FENCE = /^```mermaid[ \t]*\n([\s\S]*?)^```\s*$/gm
let ok = 0, bad = 0
for (const f of files) {
  const src = fs.readFileSync(f, 'utf8')
  for (const m of src.matchAll(FENCE)) {
    const line = src.slice(0, m.index).split('\n').length
    const rel = path.relative(ROOT, f)
    try {
      await mermaid.parse(m[1])
      ok++
      if (!quiet) console.log(`  ok   ${rel}:${line}`)
    } catch (e) {
      bad++
      const msg = String(e.message || e).split('\n').slice(0, 4).join(' | ')
      console.error(`  FAIL ${rel}:${line}\n       ${msg}`)
    }
  }
}
console.log(`\nmermaid 校验: ${ok} 通过, ${bad} 失败`)
process.exit(bad ? 1 : 0)
