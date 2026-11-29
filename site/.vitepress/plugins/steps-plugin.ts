import type { PluginSimple } from 'markdown-it'
import type MarkdownIt from 'markdown-it'

/**
 * Steps 步骤条容器:把一段「标题 | 说明 | 标记」的 Markdown 列表画成横向步骤条。
 *
 * 用法:
 *   ::: steps 启动链
 *   - 上电复位 | 芯片上电,BootROM 开始执行
 *   - BootROM | 按 boot 引脚选介质,读偏移 1KB 处 | locked
 *   - SPL | 初始化 DDR,把完整 U-Boot 搬进内存
 *   :::
 *
 * 容器参数是可选标题。每个列表项用竖线分 2 到 3 段:标题、说明、标记。
 * 标记目前认 locked(芯片内固化、用户碰不到,画成虚线框)和 output(产物,画成实心)。
 *
 * 为什么是容器 + 列表而不是 Vue 标签:HTML 块内不解析 markdown,标签里写列表会当
 * 原文;容器内的列表走完整渲染链,组件从 <li> 的文本里切字段。
 *
 * Markdown 降级:GitHub / Typora / pandoc 读到的就是一个 <div> 包着的列表,
 * 竖线分隔的文字照样能读。PDF 链路按「剥壳留 slot」处理。
 *
 * 配对机制与 code-loc / dir-tree 同款:open 行要求 :::
 * 后跟 steps;裸 ::: 只在最近有未闭合 open 时当 close。
 */

const CONTAINER_OPEN = 'container_steps_open'
const CONTAINER_CLOSE = 'container_steps_close'

const OPEN_RE = /^:::[ \t]+steps(?:[ \t]+(.+?))?[ \t]*$/
const CLOSE_RE = /^:::[ \t]*$/

function escapeAttr(value: string): string {
  return value.replace(/&/g, '&amp;').replace(/"/g, '&quot;').replace(/</g, '&lt;').replace(/>/g, '&gt;')
}

function isPending(tokens: MarkdownIt.Token[]): boolean {
  for (let i = tokens.length - 1; i >= 0; i--) {
    const type = tokens[i].type
    if (type === CONTAINER_OPEN) return true
    if (type === CONTAINER_CLOSE) return false
  }
  return false
}

export const stepsPlugin: PluginSimple = (md: MarkdownIt) => {
  md.block.ruler.after(
    'fence',
    'container_steps',
    (state, startLine, _endLine, silent) => {
      const lineStart = state.bMarks[startLine] + state.tShift[startLine]
      const lineEnd = state.eMarks[startLine]
      const line = state.src.slice(lineStart, lineEnd)

      const openMatch = OPEN_RE.exec(line)
      if (openMatch) {
        if (!silent) {
          const token = state.push(CONTAINER_OPEN, 'div', 1)
          token.block = true
          token.info = (openMatch[1] ?? '').trim()
          token.markup = ':::'
          token.map = [startLine, startLine + 1]
        }
        state.line = startLine + 1
        return true
      }

      if (CLOSE_RE.test(line) && isPending(state.tokens)) {
        if (!silent) {
          const token = state.push(CONTAINER_CLOSE, 'div', -1)
          token.block = true
          token.markup = ':::'
          token.map = [startLine, startLine + 1]
        }
        state.line = startLine + 1
        return true
      }

      return false
    },
    { alt: ['paragraph', 'reference', 'blockquote', 'list'] },
  )

  md.renderer.rules[CONTAINER_OPEN] = (tokens, idx) => {
    const title = tokens[idx].info.trim()
    return `<Steps title="${escapeAttr(title)}">\n`
  }
  md.renderer.rules[CONTAINER_CLOSE] = () => '</Steps>\n'
}
