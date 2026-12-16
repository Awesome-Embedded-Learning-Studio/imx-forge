import type MarkdownIt from 'markdown-it'
import type { ProjectConfig } from '../config/schema'
import { cppTemplateEscapePlugin } from './escape-cpp-templates'
import { kbdPlugin } from './kbd-plugin'
import { languageAliasPlugin } from './language-aliases'
import { codeFoldPlugin } from './code-fold-plugin'
import { codeLocPlugin } from './code-loc-plugin'
import { dirTreePlugin } from './dir-tree-plugin'
import { stepsPlugin } from './steps-plugin'
import { mermaidPlugin } from './mermaid-plugin'

export function resolvePlugins(md: MarkdownIt, config: ProjectConfig): void {
  // 进度跟随仓库里的 Markdown，站点上只读，不改变其他教程的列表。
  md.core.ruler.after('inline', 'todo-checklist', state => {
    if (!state.env.relativePath?.startsWith('todo/')) return
    state.tokens.forEach((token, i) => {
      if (token.type !== 'inline' || state.tokens[i - 2]?.type !== 'list_item_open') return
      const text = token.children?.[0]
      const match = text?.type === 'text' && text.content.match(/^\[([ xX])\] /)
      if (!text || !match) return
      const box = new state.Token('html_inline', '', 0)
      box.content = `<input type="checkbox" disabled${match[1] === ' ' ? '' : ' checked'}> `
      text.content = text.content.slice(match[0].length)
      token.children!.unshift(box)
    })
  })
  md.use(languageAliasPlugin)
  if (config.plugins.cppTemplateEscape) {
    cppTemplateEscapePlugin(md)
  }
  if (config.plugins.kbd) {
    md.use(kbdPlugin)
  }
  // 长代码折叠:覆写 fence 渲染器,把 >阈值行数的代码块包成 <details>。
  if (config.plugins.codeFold) {
    const lines = config.readingDefaults?.codeFoldLines ?? 20
    md.use(codeFoldPlugin(lines))
  }
  // CodeLoc 出处卡:解析 ::: code-loc 容器,把内部围栏包进 <CodeLoc>(项目 + 路径)。
  // 只新增容器 token,不动 fence 渲染链,与 code-fold/mermaid 互不干扰。
  if (config.plugins.codeLoc) {
    md.use(codeLocPlugin)
  }
  // DirTree 目录树:解析 ::: dir-tree 容器,把内部列表包进 <DirTree>(路径 + 说明)。
  // 与 code-loc 同款容器机制,挂在 fence 之后,不动 fence 渲染链。
  if (config.plugins.dirTree) {
    md.use(dirTreePlugin)
  }
  // Steps 步骤条:解析 ::: steps 容器,把「标题 | 说明 | 标记」列表画成横向步骤条。
  if (config.plugins.steps) {
    md.use(stepsPlugin)
  }
  // Mermaid:用 core ruler 把 ```mermaid fence 改型为 mermaid_diagram(交给客户端 CDN 渲染)。
  // 与 code-fold 无注册顺序要求:mermaid 在 core 阶段(渲染前)就把 token 类型改掉,
  // 故 code-fold 的 fence 渲染器永远拿不到 mermaid 块,两插件互不干扰。
  if (config.plugins.mermaid) {
    md.use(mermaidPlugin)
  }
}
