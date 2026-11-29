import type { PluginSimple } from 'markdown-it'
import type MarkdownIt from 'markdown-it'

/**
 * DirTree 目录树容器:把一段 Markdown 列表包进 <DirTree>(路径 + 说明),
 * 渲染成带文件夹图标、可折叠的目录视图,替代手画的 ASCII 树。
 *
 * 用法:
 *   ::: dir-tree out/release-latest 构建产物
 *   - uboot/ — U-Boot 编译产物
 *   - linux/ — 内核编译产物
 *     - arch/ — 架构相关产物
 *   :::
 *
 * 第一段是路径(当标题,画成等宽),其余是说明(可选,灰字)。
 *
 * 为什么是容器而不是让作者写 <DirTree> 标签:HTML 块内不解析 markdown,
 * 标签里写列表会当原文。容器内的列表走完整渲染链,输出 <ul> 进默认 slot。
 *
 * Markdown 降级:GitHub / Typora / pandoc(fenced_divs)读到的就是一个 <div>
 * 包着的普通列表,信息一字不丢。PDF 链路按「剥壳留 slot」处理。
 *
 * 配对机制与 code-loc 同款:open 行要求 args 非空(没有路径的目录树没意义),
 * 裸 ::: 只在最近有未闭合 open 时当 close;孤立裸 ::: 原样当段落,失败显眼。
 */

const CONTAINER_OPEN = 'container_dir-tree_open'
const CONTAINER_CLOSE = 'container_dir-tree_close'

const OPEN_RE = /^:::[ \t]+dir-tree[ \t]+(.+?)[ \t]*$/
const CLOSE_RE = /^:::[ \t]*$/

/** HTML 属性转义:容器参数进 <DirTree> 的属性值,必须转义 & " < >。 */
function escapeAttr(value: string): string {
  return value
    .replace(/&/g, '&amp;')
    .replace(/"/g, '&quot;')
    .replace(/</g, '&lt;')
    .replace(/>/g, '&gt;')
}

/**
 * 第一个空白处切分路径与说明;路径允许整体带单/双引号(路径含空格时用)。
 * 说明里可以再出现空格,整段当一个字符串。
 */
function parseArgs(raw: string): { path: string; note: string } {
  const trimmed = raw.trim()
  const spaceAt = trimmed.search(/\s/)
  if (spaceAt === -1) return { path: trimmed, note: '' }
  let path = trimmed.slice(0, spaceAt)
  const note = trimmed.slice(spaceAt + 1).trim()
  const quote = path[0]
  const last = path.at(-1)
  if (path.length >= 2 && (quote === '"' || quote === "'") && last === quote) {
    path = path.slice(1, -1)
  }
  return { path, note }
}

function isPending(tokens: MarkdownIt.Token[]): boolean {
  for (let i = tokens.length - 1; i >= 0; i--) {
    const type = tokens[i].type
    if (type === CONTAINER_OPEN) return true
    if (type === CONTAINER_CLOSE) return false
  }
  return false
}

export const dirTreePlugin: PluginSimple = (md: MarkdownIt) => {
  md.block.ruler.after(
    'fence',
    'container_dir-tree',
    (state, startLine, _endLine, silent) => {
      const lineStart = state.bMarks[startLine] + state.tShift[startLine]
      const lineEnd = state.eMarks[startLine]
      const line = state.src.slice(lineStart, lineEnd)

      const openMatch = OPEN_RE.exec(line)
      if (openMatch) {
        if (!silent) {
          const token = state.push(CONTAINER_OPEN, 'div', 1)
          token.block = true
          token.info = openMatch[1] ?? ''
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
    const { path, note } = parseArgs(tokens[idx].info)
    return `<DirTree path="${escapeAttr(path)}" note="${escapeAttr(note)}">\n`
  }

  md.renderer.rules[CONTAINER_CLOSE] = () => '</DirTree>\n'
}
