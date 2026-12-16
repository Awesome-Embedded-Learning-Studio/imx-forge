import { createContentLoader, createMarkdownRenderer } from 'vitepress'
import project from '../../../../project.config'

// Only this file owns writing progress. The checklists in numbered TODOs
// describe acceptance tests and must never be included in these counts.
const source = 'todo/imx-forge-教程目录.md'

function parseCatalog(markdown: string, inline: (text: string) => string) {
  const [, ...parts] = markdown.replace(/\r\n/g, '\n').split(/^## /m)
  if (!parts.length) throw new Error(`${source}：没有找到篇目`)

  return parts.map((part, i) => {
    const [header, ...chapters] = part.trim().split(/^### /m)
    const [title, ...links] = header.trim().split(/\n+/)
    const appendix = title === '随用随查'
    if (!chapters.length || !links.length) throw new Error(`${source}：${title} 缺少章节或待办链接`)

    const entries = chapters.map((chapter, j) => {
      const [heading, ...lines] = chapter.trim().split(/\n+/)
      const fail = (message: string): never => {
        throw new Error(`${source}：${heading}：${message}`)
      }
      const prefix = heading.match(/^(共读|电脑|目标系统|开发板|QEMU) · (.+)$/)
      if (!prefix && !appendix) fail('请用「实验条件 · 章名」标注标题')

      const lessons: { html: string, done: boolean, number: number }[] = []
      const references: string[] = []
      let gear = '', check = '', note = ''
      for (const line of lines) {
        const task = line.match(/^- \[([ xX])\] (.+)$/)
        if (appendix) {
          if (!/^\d+\. /.test(line)) fail('附录只列编号索引，不参与勾选')
          references.push(inline(line.replace(/^\d+\. /, '')))
        } else if (task) {
          const done = task[1] !== ' '
          const html = inline(task[2])
          if (done && !html.includes('<a ')) fail('已写小节请附正文链接')
          lessons.push({ html, done, number: lessons.length + 1 })
        } else if (line.startsWith('**器材**：')) gear = inline(line.slice(7))
        else if (line.startsWith('**进展**：')) note = inline(line.slice(7))
        else if (line.startsWith('动手检查：')) check = inline(line.slice(5))
        else fail(`无法识别的目录行：${line}`)
      }
      if (appendix ? !references.length : !lessons.length || !check || !note) {
        fail('请补齐小节、动手检查和进展，或补充附录链接')
      }
      return {
        id: `${i}-${j}`, label: prefix?.[1] ?? '索引', title: prefix?.[2] ?? heading,
        lessons, references, gear, check, note,
        written: lessons.filter(l => l.done).length,
      }
    })
    return {
      id: `part-${i + 1}`, number: appendix ? '附录' : String(i + 1).padStart(2, '0'),
      title, links: inline(links.join(' ')), entries, appendix,
      total: entries.reduce((n, e) => n + e.lessons.length, 0),
      written: entries.reduce((n, e) => n + e.written, 0),
    }
  })
}

export declare const data: ReturnType<typeof parseCatalog>

export default createContentLoader(source, {
  includeSrc: true,
  async transform([page]) {
    if (!page?.src) throw new Error(`找不到 ${source}`)
    const md = await createMarkdownRenderer(project.documentsDir)
    // The checklist and the catalog live in the same directory, so their
    // relative Markdown links resolve to the same clean VitePress URLs.
    return parseCatalog(page.src, text => md.renderInline(text, { relativePath: source, cleanUrls: true }))
  },
})
