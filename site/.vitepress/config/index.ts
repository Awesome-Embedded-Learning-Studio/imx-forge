import { defineConfig } from 'vitepress'
import type { DefaultTheme } from 'vitepress'
import { buildSidebar } from './sidebar'
import { resolvePlugins } from '../plugins'
import { mermaidPrerender } from '../plugins/mermaid-prerender'
import { articleCodeThemes } from './article-code-theme'
import { getBuildInfo } from './build-info'
import type { ProjectConfig } from './schema'
import { cp } from 'node:fs/promises'
import { resolve } from 'path'
import { fileURLToPath } from 'node:url'

// ── Load project config ──────────────────────────────────
// This file is the VitePress entry point. It reads the user's
// project.config.ts and generates the full VitePress config.
//
// Usage: user creates project.config.ts at project root, and
// this file is imported as the VitePress site config.

// Import the project config from the project root.
// The path is relative to this file's location at:
//   site/.vitepress/config/index.ts
// So ../../../project.config reaches the project root.
import projectConfig from '../../../project.config'

const primaryLocale = projectConfig.locales.find(l => l.default)!
const defaultTitle = projectConfig.title[primaryLocale.code]
const defaultDesc = projectConfig.description[primaryLocale.code]
const githubUrl = `https://github.com/${projectConfig.github.owner}/${projectConfig.github.repo}`
const editPatternBase = `${githubUrl}/edit/${projectConfig.github.branch}/${projectConfig.github.documentsPath}`

// 模块加载时算一次:git 子进程只跑一次,同一构建进程内所有引用(页脚)拿到的
// 版本/SHA/日期保持一致,也避免 dev 热重载时反复 fork git。
const buildInfo = getBuildInfo()

// Resolve docsRoot relative to this file (site/.vitepress/config/)
// 必须用 fileURLToPath 而不是 URL.pathname：后者在 Windows 上给出 "/D:/project/..."
// 这种带前导斜杠的形态，Node 的 win32 路径处理会把它当成当前盘根目录下的相对路径，
// 于是 readdirSync / existsSync 全部失败 —— 而 sidebar.ts 里的 scanDir / extractTitle
// 都有 try-catch 兜底，症状是「侧栏只剩标题、子项全空」且不报任何错。
const docsRoot = fileURLToPath(
  new URL(`../../../${projectConfig.documentsDir}`, import.meta.url)
).replace(/\/$/, '')

// 覆盖 vitepress 内置组件(alias 按 specifier 命中,写法与内置 import 完全一致):
//
// 1. VPLocalSearchBox:VPLocalSearchBox 只被 VPNavBarSearch 以
//    './VPLocalSearchBox.vue' 这一精确 specifier 引用,把它指到我们的覆盖版
//    (索引构建+查询挪进 Web Worker,防大索引下搜索一开页面就冻住主线程;
//    方案自姊妹项目 TAMCPP 移植)。
// 2. VPNavBarMenu:内置版用 `'link' in item` 做判定,同项既有 link 又有 items
//    时只渲染链接、丢掉二级菜单。覆盖版让文字可跳转、箭头可展开子分类。
// 3. VPNavScreenMenu:手机端导航屏,内置版同样 `'link' in item` 优先,复合项
//    退化成纯链接。覆盖版交给内置手风琴 VPNavScreenMenuGroup,组首插入
//    「分区总览」链接,与桌面端行为对齐。
const componentAlias = {
  './VPLocalSearchBox.vue': resolve(
    __dirname,
    '../theme/components/VPLocalSearchBox.vue'
  ),
  './VPNavBarMenu.vue': resolve(
    __dirname,
    '../theme/components/VPNavBarMenu.vue'
  ),
  './VPNavScreenMenu.vue': resolve(
    __dirname,
    '../theme/components/VPNavScreenMenu.vue'
  ),
}

// Build locales config
function buildLocales(): Record<string, any> {
  const locales: Record<string, any> = {}

  for (const locale of projectConfig.locales) {
    const locKey = locale.default ? 'root' : (locale.prefix?.replace(/\//g, '') || locale.code)
    const title = projectConfig.title[locale.code]
    const desc = projectConfig.description[locale.code]

    const baseConfig: any = {
      label: locale.label,
      lang: locale.code,
      title,
      description: desc,
    }

    if (!locale.default && locale.prefix) {
      baseConfig.link = locale.prefix
    }

    // Add locale-specific theme config (edit link, nav)
    if (!locale.default) {
      baseConfig.themeConfig = {
        nav: projectConfig.nav[locale.code] || [],
        editLink: {
          pattern: `${editPatternBase}${locale.dir ? `/${locale.dir}` : ''}/:path`,
          text: `在 GitHub 上编辑此页`,
        },
      }
    }

    locales[locKey] = baseConfig
  }

  return locales
}

// ── <head> 注入 ──────────────────────────────────────────────
// favicon 之外,当 readingUX 开启时注入两段「防闪烁」内联脚本:
// 它们在 Vue hydration 之前同步执行,把 localStorage 里持久化的字号/侧栏宽度直接应用成
// CSS 变量与 data 属性,避免「先以默认值渲染再跳变」的 FOUC。默认值取自 readingDefaults。
const head: NonNullable<ReturnType<typeof defineConfig>['head']> = [
  ['link', { rel: 'icon', href: projectConfig.favicon || `${projectConfig.base}favicon.ico` }],
  // theme-color 双值:浏览器 UI(地址栏/状态栏)跟随站点明暗底色,取值须与
  // custom.css 的 --vp-c-bg 令牌一致(骨白 #FCFAF6 / 暖炭 #17120E)
  ['meta', { name: 'theme-color', media: '(prefers-color-scheme: light)', content: '#FCFAF6' }],
  ['meta', { name: 'theme-color', media: '(prefers-color-scheme: dark)', content: '#17120E' }],
]

if (projectConfig.plugins.readingUX) {
  const defaultFont = projectConfig.readingDefaults?.fontTier ?? 'normal'
  // 字号档:校验后写 documentElement.dataset.fontSize(custom.css 的 html[data-font-size] zoom 据此生效)
  head.push([
    'script',
    {},
    `(function(){try{var s=localStorage.getItem('vp-font-size')||'${defaultFont}';if(s!=='xxsmall'&&s!=='small'&&s!=='normal'&&s!=='large'&&s!=='xxlarge'){s='normal';}document.documentElement.dataset.fontSize=s;}catch(e){}})()`,
  ])
  // 侧栏 / 大纲宽度:clamp 到合法区间,越界回落默认(防篡改 / 旧脏值)
  const sbDef = projectConfig.readingDefaults?.sidebarWidth ?? 272
  const aDef = projectConfig.readingDefaults?.asideWidth ?? 256
  head.push([
    'script',
    {},
    `(function(){try{var w=parseInt(localStorage.getItem('vp-sidebar-width'));if(!w||w<200||w>480){w=${sbDef};}document.documentElement.style.setProperty('--vp-sidebar-width',w+'px');var a=parseInt(localStorage.getItem('vp-aside-width'));if(!a||a<180||a>360){a=${aDef};}document.documentElement.style.setProperty('--vp-aside-width',a+'px');}catch(e){}})()`,
  ])
}

export default defineConfig({
  srcDir: `../${projectConfig.documentsDir}`,
  title: defaultTitle,
  description: defaultDesc,
  lang: primaryLocale.code,
  base: projectConfig.base,
  cleanUrls: true,
  lastUpdated: true,
  // 精确豁免:boot-chain 卷连载中的预告性链接(指向尚未写出的篇目)。
  // 对应篇目落地后删掉对应条目,恢复整卷的死链拦截。
  ignoreDeadLinks: ['./08_spl_sidebar'],

  // VitePress 内置 sitemap:只有给了 hostname 才会在 dist 根生成 sitemap.xml
  // (public/robots.txt 的 Sitemap: 行指向它)。hostname 必须带 base 且以 /
  // 结尾——生成器用 new URL(页面相对路径, hostname) 拼 URL,少结尾斜杠会把
  // /imx-forge 整段吃掉。transformItems 剔掉 404:它指向一个永远 404 的地址,
  // 没有收录价值。
  sitemap: {
    hostname: 'https://awesome-embedded-learning-studio.github.io/imx-forge/',
    transformItems: (items) => items.filter((item) => item.url !== '404'),
  },

  // 所有 HTML 写完后,起 headless Chrome 把 ```mermaid 预渲染成 SVG 内联(首屏即有图)。
  // 没 Chrome / puppeteer 时打 warning 跳过,客户端照常渲染;MERMAID_PRERENDER=0 可关。
  async buildEnd(siteConfig) {
    // 保留教材中的相对路径，让本地 Markdown 预览和发布站点共用一份插图。
    const courseAssets = 'tutorial/linux-basics/00-course/assets'
    await cp(resolve(siteConfig.srcDir, courseAssets), resolve(siteConfig.outDir, courseAssets), {
      recursive: true,
    })
    if (projectConfig.plugins.mermaid) await mermaidPrerender(siteConfig)
  },

  vue: {
    template: {
      compilerOptions: {
        isCustomElement: (tag: string) => tag.includes('-') || tag.includes('.'),
      },
      // <video>/<source> 引 public/ 里的媒体时,别让 Vue 把 src/poster 当打包资源去 import:
      // 它们是运行时 public 路径(已含 base),交给浏览器直接请求即可。
      transformAssetUrls: {
        video: [],
        source: [],
      },
    },
  },

  locales: buildLocales(),

  head,

  markdown: {
    lineNumbers: true,
    math: projectConfig.plugins.math ?? false,
    // 自调柔和双主题:基于 github-light/dark 按映射表重映射前景色(config/article-code-theme.ts),
    // 与 theme/article-code.css 的代码卡体系配套;语法 scope 全保留,只换颜色。
    theme: articleCodeThemes,
    config(md) {
      resolvePlugins(md, projectConfig)
    },
  },

  vite: {
    publicDir: resolve(__dirname, '../public'),
    resolve: {
      alias: componentAlias,
    },
    // mermaid / @panzoom/panzoom 都只在客户端动态 import(mermaid 渲染时、panzoom
    // 点全屏放大后),SSR 构建时外置,避免 SSR bundle 打包浏览器侧重依赖(会因 DOM
    // 依赖失败)。客户端构建照常拆成独立 chunk。
    ssr: {
      external: ['mermaid', '@panzoom/panzoom'],
    },
    build: {
      chunkSizeWarningLimit: 5000,
    },
  },

  themeConfig: {
    nav: projectConfig.nav[primaryLocale.code] || [],
    sidebar: buildSidebar(docsRoot, projectConfig),

    search: {
      provider: 'local',
      // 导航栏搜索按钮(VPNavBarSearchButton,内置件)的文案也走这里:不配则 SSG
      // 产物里按钮仍是英文 "Search"。模态框文案已内置在覆盖版 VPLocalSearchBox。
      options: {
        translations: {
          button: {
            buttonText: '搜索',
            buttonAriaLabel: '搜索',
          },
        },
      },
    },

    editLink: {
      pattern: `${editPatternBase}/:path`,
      text: '在 GitHub 上编辑此页',
    },

    // 页脚 message 显示 版本 · 短SHA · 构建日期(与 TAMCPP 同款);版本唯一真相源是 git tag
    footer: {
      message: `${buildInfo.version} · ${buildInfo.sha} · ${buildInfo.date}`,
      copyright: projectConfig.copyright,
    },

    socialLinks: [
      { icon: 'github', link: githubUrl },
    ],
  } satisfies DefaultTheme.Config,
})
