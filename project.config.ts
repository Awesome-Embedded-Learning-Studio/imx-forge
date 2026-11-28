import { defineProject } from './site/.vitepress/config/schema'

export default defineProject({
  name: 'imx-forge',
  title: { 'zh-CN': 'IMX-Forge的教程文档' },
  description: { 'zh-CN': 'IMX-Forge，专注于IMX6ULL的教程文档网站' },
  base: '/imx-forge/',
  copyright: 'Copyright © 2026 Charliechen - 保留所有权利',

  documentsDir: 'document',
  siteDir: 'site',

  locales: [
    { code: 'zh-CN', label: '中文', default: true },
  ],

  // 顶层导航 = 7 个学习分区 + 速查 + 更多，与侧栏分区（见 sidebar.sections）一一对应。
  // 读者向（教程）与维护者向（架构/CI/脚本/发布）分开，后者统一收进「更多」。
  // 顶层导航 = 7 个学习分区 + 更多。每个分区项「文字」是链接(点击直达分区总览),
  // 「右侧箭头」展开二级菜单(列出该分区包含的章节)。这是主题覆盖后的复合行为
  // (见 site/.vitepress/theme/components/NavSplitItem.vue):VitePress 内置版
  // 只要项里有 link 就会丢掉 items,所以必须覆盖。
  // 顶栏 = 4 个一级入口 + 教程 mega menu。
  // 教程把 7 个学习分区摊成一屏,其余三组收二级菜单:导航最小宽度从 938px 降到
  // 700 出头,1100px 视口下不再把右侧内容挤出屏幕(旧配置 10 项,1100px 就开始切)。
  // 首页入口由左侧 logo 承担,GitHub 入口由右上角 socialLinks 图标承担,不再占导航位。
  nav: {
    'zh-CN': [
      {
        text: '教程',
        link: '/tutorial/',
        activeMatch: '^/tutorial/',
        columns: [
          {
            title: '快速上手',
            links: [
              { text: '学习路线图', link: '/tutorial/start/00_roadmap' },
              { text: 'Docker 一键环境', link: '/tutorial/start/06_docker_basics' },
              { text: '没有板子？QEMU 直启', link: '/tutorial/emu/01_why_emulation' },
              { text: '硬件清单与接线', link: '/tutorial/start/03_hardware_quick_reference' },
            ],
          },
          {
            title: '环境与基础',
            links: [
              { text: 'Linux 基础预备营', link: '/tutorial/linux-basics/' },
              { text: 'Docker 教程', link: '/tutorial/start/06_docker_basics' },
              { text: '开发环境配置', link: '/tutorial/workflow/' },
            ],
          },
          {
            title: '系统构建',
            links: [
              { text: 'U-Boot 移植', link: '/tutorial/uboot/' },
              { text: '内核移植', link: '/tutorial/kernel/' },
              { text: '根文件系统', link: '/tutorial/rootfs/' },
              { text: 'Buildroot 构建', link: '/tutorial/buildroot/' },
            ],
          },
          {
            title: '驱动与实战',
            links: [
              { text: '驱动开发', link: '/tutorial/driver/' },
              { text: '应用项目 light-meter', link: '/tutorial/project/' },
              { text: '完整系统构建', link: '/tutorial/build/04_full_system_build' },
            ],
          },
          {
            title: '模拟与调试',
            links: [
              { text: 'QEMU 板级模拟', link: '/tutorial/emu/' },
              { text: '调试与排错', link: '/tutorial/debug/' },
            ],
          },
          {
            title: '烧录与进阶',
            links: [
              { text: '镜像与烧录', link: '/tutorial/flash/' },
              { text: '构建进阶', link: '/tutorial/build/' },
            ],
          },
          {
            title: '速查与参考',
            links: [
              { text: '命令速查', link: '/tutorial/commands/' },
              { text: '第三方支持', link: '/tutorial/third_party/' },
            ],
          },
          {
            title: '全部教程',
            links: [
              { text: '7 个学习分区总览', link: '/tutorial/' },
              { text: '来稿与投稿', link: '/tutorial/contrib/' },
            ],
          },
        ],
      },
      {
        text: '参考',
        link: '/reference/',
        activeMatch: '^/(reference|tutorial/(commands|third_party))|^/engineering/scripts/',
        items: [
          { text: '参考手册', link: '/reference/' },
          { text: '命令速查', link: '/tutorial/commands/' },
          { text: '第三方支持', link: '/tutorial/third_party/' },
          { text: '脚本手册', link: '/engineering/scripts/' },
        ],
      },
      {
        text: '社区',
        activeMatch: '^/(community|tutorial/contrib)/',
        items: [
          { text: '常见问题', link: '/community/qa/' },
          { text: '技术笔记', link: '/community/notes/' },
          { text: '贡献者', link: '/community/team/' },
          { text: '来稿', link: '/tutorial/contrib/' },
          { text: 'QQ 交流群', link: 'https://qm.qq.com/q/tEsFhL8eB2' },
        ],
      },
      {
        text: '更多',
        items: [
          { text: '项目架构', link: '/engineering/architecture/' },
          { text: 'CI/CD', link: '/engineering/ci/' },
          { text: '发布流程', link: '/engineering/release/' },
          { text: '开发指南', link: '/engineering/development/' },
          { text: '待办清单', link: '/todo/' },
        ],
      },
    ],
  },

  sidebar: {
    // tutorial 卷已移除:整个教程区改由 sections 按学习分区注册（见下）。
    // 其余顶端目录仍是「一目录一卷」的自动扫描。
    volumes: [
      { name: 'architecture', srcDir: 'engineering/architecture', urlPrefix: '/engineering/architecture' },
      { name: 'ci', srcDir: 'engineering/ci', urlPrefix: '/engineering/ci' },
      { name: 'scripts', srcDir: 'engineering/scripts', urlPrefix: '/engineering/scripts' },
      { name: 'development', srcDir: 'engineering/development', urlPrefix: '/engineering/development' },
      { name: 'modules', srcDir: 'engineering/modules', urlPrefix: '/engineering/modules' },
      { name: 'release', srcDir: 'engineering/release', urlPrefix: '/engineering/release' },
      { name: 'team', srcDir: 'community/team', urlPrefix: '/community/team' },
      { name: 'notes', srcDir: 'community/notes', urlPrefix: '/community/notes' },
      { name: 'qa', srcDir: 'community/qa', urlPrefix: '/community/qa' },
      { name: 'todo', srcDir: 'todo', urlPrefix: '/todo' },
      { name: 'reference', srcDir: 'reference', urlPrefix: '/reference' },
    ],

    // /tutorial/ 总览页的侧栏:只列 7 个分区与来稿,不再展开 18 个目录 288 篇。
    extra: {
      '/tutorial/': [
        { text: '教程总览', link: '/tutorial/' },
        { text: '快速上手', link: '/tutorial/#快速上手' },
        { text: '环境与基础', link: '/tutorial/#环境与基础' },
        { text: '系统构建', link: '/tutorial/#系统构建' },
        { text: '驱动与实战', link: '/tutorial/#驱动与实战' },
        { text: '模拟与调试', link: '/tutorial/#模拟与调试' },
        { text: '烧录与进阶', link: '/tutorial/#烧录与进阶' },
        { text: '速查与参考', link: '/tutorial/#速查与参考' },
        { text: '来稿', link: '/tutorial/contrib/' },
      ],
    },

    // 学习分区:每个分区横跨若干物理目录,同一份侧栏数组挂到各目录前缀上。
    // 分区总览已并入 /tutorial/ 总览页(2026-11-28 拆壳),slug 只作逻辑标识,不再有物理目录。
    // VitePress 按路径段数降序匹配前缀，故 4 段的 /tutorial/<dir>/ 恒优先于 3 段的 /tutorial/。
    sections: [
      {
        slug: 'getting-started',
        title: '快速上手',
        // 不拥有物理目录:总览页是跨目录精选,侧栏入口手工列出。
        dirs: [],
        links: [
          { text: '学习路线图', link: '/tutorial/start/00_roadmap' },
          { text: 'Docker 一键环境', link: '/tutorial/start/06_docker_basics' },
          { text: '没有板子？QEMU 直启', link: '/tutorial/emu/01_why_emulation' },
          { text: '硬件清单与接线', link: '/tutorial/start/03_hardware_quick_reference' },
          { text: '首次上电验收', link: '/tutorial/start/05_first_boot_check' },
          { text: '全部教程总览', link: '/tutorial/' },
        ],
      },
      { slug: 'foundations', title: '环境与基础', dirs: ['linux-basics', 'workflow'] },
      {
        slug: 'system-build',
        title: '系统构建',
        dirs: ['start', 'uboot', 'kernel', 'rootfs', 'buildroot'],
      },
      { slug: 'driver-dev', title: '驱动与实战', dirs: ['driver', 'project'] },
      { slug: 'emulation', title: '模拟与调试', dirs: ['emu', 'debug'] },
      { slug: 'flashing', title: '烧录与进阶', dirs: ['flash', 'build'] },
      { slug: 'cheatsheet', title: '速查与参考', dirs: ['commands', 'third_party'] },
    ],
  },

  github: {
    owner: 'Awesome-Embedded-Learning-Studio',
    repo: 'imx-forge',
    branch: 'main',
    documentsPath: 'document',
  },

  build: {
    concurrency: 4,
    rootPages: ['index.md'],
    rootAssets: [],
  },

  plugins: {
    cppTemplateEscape: true,
    kbd: true,
    math: true,
    // 阅读体验三件套(字号切换 / 侧栏拖拽 / 阅读进度条)+ 长代码折叠:默认开启。
    // readingUX / codeFold 不写也默认 true(defineProject 兜底),这里显式写明意图。
    readingUX: true,
    codeFold: true,
    // CodeLoc 出处卡:开启 —— ::: code-loc 项目 路径 容器把围栏包成「项目徽章 +
    // 文件路径(可点复制)」的出处卡,容器内围栏走原生渲染链(高亮/复制/行号)。
    codeLoc: true,
    // Mermaid 图表:开启 —— ```mermaid 块渲染为 SVG(客户端 npm mermaid 按需加载,打进
    // 独立懒加载 chunk,离线可用;当前页真有图才下载)。需关闭时改 false。
    mermaid: true,
  },

  // 阅读体验默认值(可选;首次访问、未拖拽过时使用)。
  readingDefaults: {
    fontTier: 'normal',
    sidebarWidth: 272,
    asideWidth: 256,
    codeFoldLines: 20,
  },

  // 首页截图轮播:复用现有 public/ 图片,立即可用。
  // 想换真实 UI 截图:把 png 丢进 site/.vitepress/public/,改下面的 src 即可。
  homeScreenshots: [
    {
      src: '/lcd-on.jpg',
      href: '/tutorial/uboot/',
      title: 'U-Boot 点亮 LCD',
      desc: '上电即见 —— Bootloader 阶段就把 7 寸屏幕点亮',
    },
    {
      src: '/tutorial/project/light-meter/mock-light.png',
      href: '/tutorial/project/light-meter/',
      title: 'light-meter 照度摆件',
      desc: '从桌面 Mock 到板子真机 —— 一个嵌入式 Qt 工程的完整造法',
    },
    {
      src: '/linux7.png',
      href: '/tutorial/kernel/',
      title: '主线 Linux 7 运行',
      desc: '上游主线内核在 i.MX6ULL 上稳定运行',
    },
    {
      src: '/build_linux.png',
      href: '/tutorial/kernel/',
      title: '内核编译实时进度',
      desc: 'buildmeter 解析 kbuild —— 数千个编译单元逐个点亮,长构建不再黑盒',
    },
    {
      src: '/build_buildroot.png',
      href: '/tutorial/rootfs/',
      title: 'rootfs 编译进度',
      desc: 'buildroot 全包序 + ninja 子进度 + All Packages 计数,漫长构建一目了然',
    },
    {
      src: '/Awesome-Embedded.png',
      href: '/',
      title: 'IMX-Forge 文档站',
      desc: '从工具链到 QT 应用的完整学习路径',
    },
  ],

  // 首页「从哪开始」三条路径:按读者手上的条件分流,替代原来 9 张同重特性卡里的前排。
  // 卡片高度有限,desc 控制在两行内;cta 是卡片底部的行动文案。
  homeStartPaths: [
    {
      tag: '零基础',
      title: '先补 Linux 底子',
      desc: '38 篇 Ubuntu 实用教程,从命令行到交叉编译,学完能独立看懂后面每一条命令。',
      link: '/tutorial/linux-basics/',
      cta: '从 Linux 基础开始',
    },
    {
      tag: '手上有板子',
      title: '先把系统跑起来',
      desc: '对硬件接口、装工具链、烧第一版镜像,再按顺序走 U-Boot、内核、rootfs。',
      link: '/tutorial/start/00_roadmap',
      cta: '看学习路线图',
    },
    {
      tag: '还没有板子',
      title: 'QEMU 上先跑通',
      desc: 'Docker 起工具链,QEMU 模拟 i.MX6ULL 板级,没有硬件也能跟完整条主线。',
      link: '/tutorial/emu/01_why_emulation',
      cta: '走模拟路线',
    },
  ],

  // 首页七个学习分区紧凑列表:一行一个分区,篇数是各分区物理目录下 .md 的实际计数
  // (快速上手跨目录精选,按入口数写)。目录增删后要回来更新这里的数字。
  homeSections: [
    { no: '01', title: '快速上手', desc: '三条最短路径:有板、没板、已配好环境,各走一条。', count: '5 个入口', link: '/tutorial/#快速上手' },
    { no: '02', title: '环境与基础', desc: 'Linux 底子,加一套开箱即用的开发环境。', count: '45 篇', link: '/tutorial/#环境与基础' },
    { no: '03', title: '系统构建', desc: '工具链、U-Boot、内核、rootfs、Buildroot 到整机启动。', count: '94 篇', link: '/tutorial/#系统构建' },
    { no: '04', title: '驱动与实战', desc: '字符设备到 pinctrl/GPIO,收口到 light-meter 项目。', count: '128 篇', link: '/tutorial/#驱动与实战' },
    { no: '05', title: '模拟与调试', desc: '没有板子怎么跑,跑不通怎么查。', count: '14 篇', link: '/tutorial/#模拟与调试' },
    { no: '06', title: '烧录与进阶', desc: '镜像写进 SD 卡或 eMMC,构建流程工程化。', count: '16 篇', link: '/tutorial/#烧录与进阶' },
    { no: '07', title: '速查与参考', desc: '命令、参数、第三方组件,不按顺序读。', count: '6 篇', link: '/tutorial/#速查与参考' },
  ],

  // 首页学习路线图:阶段卡 + 状态徽标 + 章数。
  homeRoadmap: {
    title: '学习路线图',
    next:
      '推荐顺序:快速上手 → 环境与基础 → 系统构建 → 驱动与实战。模拟与调试、烧录与进阶可按需穿插;没有板子的朋友从「快速上手」里的 QEMU 直启进入即可。速查与参考随时翻。',
    stages: [
      {
        no: '阶段 1',
        name: '快速上手',
        dir: 'getting-started',
        desc: '三条最短路径:有板走硬件速查与首启验收,无板走 Docker + QEMU 直启,已配环境直接进系统构建。',
        status: 'done',
        link: '/tutorial/#快速上手',
      },
      {
        no: '阶段 2',
        name: '环境与基础',
        dir: 'foundations',
        desc: 'Ubuntu 命令行、Shell、文件系统、进程、网络打底;Docker 一键部署 ARM GNU Toolchain 15.2;WSL2/远程/串口/传文件把开发台配齐。',
        status: 'done',
        link: '/tutorial/#环境与基础',
      },
      {
        no: '阶段 3',
        name: '系统构建',
        dir: 'system-build',
        desc: '工具链与入门准备 → U-Boot 移植 → 主线内核 → BusyBox 手搓 rootfs → Buildroot 工程化 → 完整系统实战启动。',
        status: 'done',
        link: '/tutorial/#系统构建',
      },
      {
        no: '阶段 4',
        name: '驱动与实战',
        dir: 'driver-dev',
        desc: '字符设备 → 设备树 → pinctrl/GPIO → I2C/SPI/RTC/触摸/音频,再到 light-meter 完整产品级项目 —— 本教程的核心重头戏。',
        status: 'reviewing',
        link: '/tutorial/#驱动与实战',
      },
      {
        no: '阶段 5',
        name: '模拟与调试',
        dir: 'emulation',
        desc: '没板子也能跑:mcimx6ul-evk + 16 个外设模型补丁;gdbserver 远程调试、strace/core dump、串口日志读法。',
        status: 'done',
        link: '/tutorial/#模拟与调试',
      },
      {
        no: '阶段 6',
        name: '烧录与进阶',
        dir: 'flashing',
        desc: '存储介质与分区、i.MX6ULL 启动流程与偏移、整包镜像设计、SD/UUU+eMMC 烧录;构建目录、patch 工作流与 rootfs overlay。',
        status: 'done',
        link: '/tutorial/#烧录与进阶',
      },
      {
        no: '阶段 7',
        name: '速查与参考',
        dir: 'cheatsheet',
        desc: '镜像构建/检查/存储/烧录命令速查,第三方组件说明,以及脚本手册与参考手册索引。',
        status: 'done',
        link: '/tutorial/#速查与参考',
      },
    ],
  },

  // 首页社区区块:QQ 交流群。留空/不设则首页不渲染(与 homeScreenshots/homeRoadmap 同开关约定)。
  // qrCode 走 public/ 相对路径,组件内 withBase 补 base。
  community: {
    title: '技术交流',
    qq: {
      group: '645248275',
      link: 'https://qm.qq.com/q/tEsFhL8eB2',
      qrCode: '/qq-group.svg',
      desc: '搭建环境卡住、内核跑不起来、驱动写了没反应 —— 进群问作者和同学。',
    },
  },

  favicon: '/imx-forge/Awesome-Embedded.ico',

  homeBanner: {
    'zh-CN': '新手必读：不知道从哪里开始？请先查看 <a href="/imx-forge/tutorial/start/00_roadmap">学习路线图</a>，了解嵌入式Linux的学习路径和项目结构。',
  },
})
