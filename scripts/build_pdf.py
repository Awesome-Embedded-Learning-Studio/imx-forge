#!/usr/bin/env python3
"""IMX-Forge 教程 → 单本 PDF(纯 Python)。

链路:pandoc(markdown → html5,带目录与代码高亮)+ WeasyPrint(html → pdf,CSS Paged Media)。
绕开 VitePress / 网站 / Chromium,直接渲染 document/ 下的 markdown 源为一本书。

章节阅读顺序复刻 site/.vitepress/config/sidebar.ts 的 sortEntries + LEARNING_ORDER + 卷顺序,
所以「想调顺序」= 改 document/ 里的目录名/数字前缀(与网站侧边栏一致),不用改本脚本。

用法(免 root):
  uv run --with pypandoc-binary --with weasyprint python3 scripts/build_pdf.py
"""
import re
import sys
from datetime import date
from pathlib import Path

import pypandoc
from weasyprint import HTML

ROOT = Path(__file__).resolve().parent.parent
DOC = ROOT / 'document'
OUT = ROOT / 'dist-pdf' / 'imx-forge.pdf'
CSS_FILE = ROOT / 'scripts' / 'book.css'

# ── 封面元信息(固化在脚本顶部;纯 Python,不依赖 project.config.ts)────────────
META = {
    'eyebrow': 'IMX-Forge · 整站教程 PDF',
    'title': 'IMX-Forge 的教程文档',
    'subtitle': '专注于 IMX6ULL 的嵌入式 Linux 教程',
    'author': 'Awesome-Embedded-Learning-Studio · Charliechen',
}


def cover_html() -> str:
    """美化封面:眉题 / 书名 / 副标题 / 装饰线 / 作者 / 生成日期。"""
    return f"""
<section class="cover">
  <div class="cover-eyebrow">{META['eyebrow']}</div>
  <h1 class="cover-title">{META['title']}</h1>
  <div class="cover-sub">{META['subtitle']}</div>
  <div class="cover-rule"></div>
  <div class="cover-meta">
    <div class="cover-author">{META['author']}</div>
    <div class="cover-date">{date.today().isoformat()} 自动生成</div>
  </div>
</section>
"""

# 与 sidebar.ts 保持一致
LEARNING_ORDER = [
    'linux-basics', 'start', 'docker', 'uboot', 'kernel', 'rootfs',
    'driver', 'practical', 'flash', 'commands', 'build', 'third_party',
]
# 卷顺序遵循 project.config 里 sidebar.volumes 的定义
# (卷名, 相对 document/ 的目录)。卷名只用于 part-break 标题,目录才是实际路径;
# 和 project.config.ts sidebar.volumes 的 srcDir 保持一致。
VOLUMES = [
    ('tutorial', 'tutorial'),
    ('architecture', 'engineering/architecture'),
    ('ci', 'engineering/ci'),
    ('scripts', 'engineering/scripts'),
    ('development', 'engineering/development'),
    ('modules', 'engineering/modules'),
    ('release', 'engineering/release'),
    ('team', 'community/team'),
    ('notes', 'community/notes'),
    ('qa', 'community/qa'),
    ('todo', 'todo'),
]
VOLUME_TITLE = {
    'tutorial': '教程', 'architecture': '架构', 'ci': 'CI/CD', 'scripts': '脚本',
    'development': '开发', 'modules': '模块', 'release': '发布', 'team': '贡献者',
    'notes': '工程笔记', 'qa': 'QA', 'todo': '待办',
}
SKIP_ENTRIES = {'hooks', 'stylesheets', 'javascripts', 'images', 'logo', 'logs'}
SKIP_FILES = {'index.md', 'tags.md', 'README.md'}


def sort_key(name: str):
    """复刻 sidebar.ts 的 sortEntries:数字前缀优先 → LEARNING_ORDER → 字典序。"""
    m = re.match(r'^(\d+)', name)
    if m:
        return (0, int(m.group(1)), name)
    if name in LEARNING_ORDER:
        return (1, LEARNING_ORDER.index(name), name)
    return (2, 0, name)


def collect(dirpath: Path):
    """DFS 收集 .md,顺序同 sidebar.ts scanDir;目录自身的 index.md 排在该目录最前。"""
    ordered: list[Path] = []
    idx = dirpath / 'index.md'
    if idx.exists():
        ordered.append(idx)
    try:
        entries = [e for e in sorted(dirpath.iterdir(), key=lambda p: sort_key(p.name))
                   if not e.name.startswith('.') and e.name not in SKIP_ENTRIES]
    except FileNotFoundError:
        return ordered
    for e in entries:
        if e.name in SKIP_FILES:
            continue
        if e.is_dir():
            ordered.extend(collect(e))
        elif e.suffix == '.md':
            ordered.append(e)
    return ordered


def ordered_files():
    files: list[Path] = []
    for _vol, rel in VOLUMES:
        vdir = DOC / rel
        if vdir.exists():
            files.extend(collect(vdir))
    # 根级附录页(非首页/README),按名排序追加
    for md in sorted(DOC.glob('*.md'), key=lambda p: sort_key(p.stem)):
        if md.name in {'index.md', 'README.md'}:
            continue
        files.append(md)
    return files


# ── markdown 预处理:剥离 VitePress 专属语法,得到 pandoc 能干净处理的 md ──────────
#
# Vue 组件在 PDF 里的去向分三类:
#   1. 纯导航/装饰(PageHeader、ChapterNav、StepFlow、StatusTag 等):开闭标签一起删,
#      中间若有内容也一起删(这类组件 slot 本来就是空的或只有装饰)。
#   2. 行内语义组件(ChapterLink):剥标签、留文字,文字本身就是信息。
#   3. 带 slot 的内容组件(HexHeaderViewer、MemLayoutBar、InfoCard、StepItem):
#      属性只给富视图用,slot 里是作者手写的降级说明,剥壳留 slot。
#      自闭合(没写 slot)照样剥壳,但记 warning,提醒作者补降级内容。
# 名单外的 PascalCase 标签按第 3 类处理并 warning,不再静默吞掉。
VUE_DROP_TAGS = {
    'RoadMap', 'RoadMapPhase', 'PageHeader', 'HomeTipBanner', 'HomeArchDiagram',
    'DocNavCards', 'ChapterNav', 'StatusTag', 'StepFlow', 'ArticleContributors',
}
VUE_KEEP_SLOT_TAGS = {'InfoCard', 'StepItem', 'HexHeaderViewer', 'MemLayoutBar', 'Steps'}
KNOWN_VUE_COMPONENTS = VUE_DROP_TAGS | VUE_KEEP_SLOT_TAGS | {'ChapterLink', 'Badge'}

_VUE_TAG_NAME = r'[A-Z][A-Za-z0-9]*'
VUE_SELF_CLOSING = re.compile(rf'<({_VUE_TAG_NAME})\b[^>]*/>')
CHAPTER_LINK = re.compile(r'<ChapterLink\b[^>]*>(.*?)</ChapterLink>', re.S)
FRONTMATTER = re.compile(r'\A---\n.*?\n---\s*\n', re.S)
_ATTR_TEXT = re.compile(r'\btext="([^"]*)"')
# ::: dir-tree <path> [note] 容器:PDF 里转成「路径(说明)」一行加粗 + 原列表,
# 列表本身是 Markdown 不用动;只处理开标签行,闭标签 ::: 直接删。
DIR_TREE_OPEN = re.compile(r'^:::[ \t]+dir-tree[ \t]+(?P<path>\S+)(?:[ \t]+(?P<note>.+?))?[ \t]*$', re.M)
# ::: steps [标题] 容器:PDF 里转成一行斜体标题 + 原列表(列表是 Markdown 不用动);
# 列表项里的「标题 | 说明 | 标记」竖线在 PDF 里照读,标记 locked/output 是作者看的,
# 剥掉免得读者困惑。闭标签 ::: 只在 steps 开着时删。
STEPS_OPEN = re.compile(r'^:::[ \t]+steps(?:[ \t]+(?P<title>.+?))?[ \t]*$', re.M)

_strip_warnings: list[str] = []


def strip_warnings() -> list[str]:
    return list(_strip_warnings)


def reset_warnings():
    _strip_warnings.clear()


def _warn(path_hint: str, msg: str):
    _strip_warnings.append(f'{path_hint}: {msg}')


def _find_tag_end(md: str, start: int) -> int:
    """从 start(指向 '<')找到匹配的 '>' 下标;属性值引号里的 '>' 不算。找不到返回 -1。"""
    i = start + 1
    in_quote: str | None = None
    n = len(md)
    while i < n:
        c = md[i]
        if in_quote:
            if c == in_quote:
                in_quote = None
        elif c in ('"', "'"):
            in_quote = c
        elif c == '>':
            return i
        i += 1
    return -1


def _scan_protected_runs(md: str) -> list[tuple[int, int]]:
    """标出 fenced code 块与行内代码在 md 里的区间 [start, end)。
    这些区间里的尖括号是正文(如 ip link 输出里的 <LOOPBACK,UP>、C++ 模板参数 <Sensor>),不是标签。"""
    runs: list[tuple[int, int]] = []
    i = 0
    n = len(md)
    fence_re = re.compile(r'^(`{3,}|~{3,})', re.M)
    while i < n:
        fm = fence_re.search(md, i)
        if not fm:
            break
        marker = fm.group(1)
        ch = re.escape(marker[0])
        close_re = re.compile(rf'^{ch}{{{len(marker)},}}[ \t]*$', re.M)
        cm = close_re.search(md, fm.end())
        end = cm.end() if cm else n
        runs.append((fm.start(), end))
        i = end
    # 行内代码只在不属于 fenced 块的区间里找
    spans: list[tuple[int, int]] = []
    pos = 0
    for a, b in runs + [(n, n)]:
        if a > pos:
            for im in re.finditer(r'`[^`\n]+`', md[pos:a]):
                spans.append((pos + im.start(), pos + im.end()))
        if a < b:
            spans.append((a, b))
        pos = b
    return spans


def _protected_at(runs: list[tuple[int, int]], pos: int) -> bool:
    """pos 是否落在受保护区间内(二分)。runs 有序且不重叠。"""
    lo, hi = 0, len(runs)
    while lo < hi:
        mid = (lo + hi) // 2
        a, b = runs[mid]
        if pos < a:
            hi = mid
        elif pos >= b:
            lo = mid + 1
        else:
            return True
    return False


def _next_unprotected(md: str, runs: list[tuple[int, int]], pos: int, pattern: str):
    """从 pos 起找第一个不受保护的模式匹配。返回 (start, end) 或 None。"""
    rx = re.compile(pattern)
    while True:
        m = rx.search(md, pos)
        if not m:
            return None
        if not _protected_at(runs, m.start()):
            return m
        # 落在保护区间内,跳到该区间末尾再找
        a, b = next(r for r in runs if r[0] <= m.start() < r[1])
        pos = b


def _strip_vue_components(md: str, path_hint: str) -> str:
    """从左到右扫 PascalCase 标签,按三类规则剥壳。
    代码块与行内代码受保护,里面的尖括号不当标签;组件 slot 里即使放了 fenced code,
    开闭标签照样能配上。成对标签的 slot 原样保留。"""
    runs = _scan_protected_runs(md)
    out: list[str] = []
    i = 0
    n = len(md)
    while i < n:
        m = _next_unprotected(md, runs, i, rf'<({_VUE_TAG_NAME})\b')
        if not m:
            out.append(md[i:])
            break
        lt = m.start()
        name = m.group(1)
        gt = _find_tag_end(md, lt)
        if gt < 0:
            out.append(md[i:m.end()])
            i = m.end()
            continue
        tag = md[lt:gt + 1]
        self_closing = tag.rstrip().endswith('/>')
        out.append(md[i:lt])
        i = gt + 1

        if name not in KNOWN_VUE_COMPONENTS:
            _warn(path_hint, f'未登记的 PascalCase 标签 <{name}>,已按剥壳留 slot 处理,请确认它是组件还是代码')
        if self_closing:
            if name == 'Badge':
                # <Badge text="推荐" /> 的文字本身就是信息,剥壳留字
                tm = _ATTR_TEXT.search(tag)
                if tm and tm.group(1):
                    out.append(tm.group(1))
            elif name in VUE_KEEP_SLOT_TAGS:
                _warn(path_hint, f'<{name} /> 自闭合无 slot,PDF 里这段为空,请补降级说明')
            continue

        # 找配对的闭标签(支持同名嵌套),记下最外层闭标签的起点
        depth = 1
        j = i
        inner_end = -1
        while depth > 0:
            no = _next_unprotected(md, runs, j, rf'<{name}\b')
            nc = _next_unprotected(md, runs, j, rf'</{name}\s*>')
            if not nc:
                _warn(path_hint, f'<{name}> 没有配对的闭标签,按自闭合处理')
                break
            if no and no.start() < nc.start():
                depth += 1
                j = no.end()
            else:
                depth -= 1
                inner_end = nc.start()
                j = nc.end()
        if inner_end < 0:
            continue
        if name not in VUE_DROP_TAGS:
            out.append(md[i:inner_end])  # 剥壳留 slot
        i = j
    return ''.join(out)


def _dir_tree_to_markdown(md: str, path_hint: str) -> str:
    """::: dir-tree 容器 → 一行「路径 说明」+ 容器内的列表。
    闭标签 ::: 只在 dir-tree 开着时删,不碰 details/tip 等别的容器的闭标签。"""

    def open_repl(m: re.Match) -> str:
        path, note = m.group('path').strip('"\''), (m.group('note') or '').strip()
        return f'**`{path}`**' + (f' — {note}' if note else '') + '\n'

    out = []
    depth = 0
    for ln in md.split('\n'):
        if DIR_TREE_OPEN.match(ln):
            out.append(open_repl(DIR_TREE_OPEN.match(ln)))
            depth += 1
            continue
        if depth > 0 and re.match(r'^:::[ \t]*$', ln):
            depth -= 1
            continue
        out.append(ln)
    return '\n'.join(out)


def _steps_to_markdown(md: str) -> str:
    """::: steps 容器 → 斜体标题行 + 列表;列表项尾部的 | locked / | output 剥掉。"""
    out = []
    depth = 0
    for ln in md.split('\n'):
        m = STEPS_OPEN.match(ln)
        if m:
            title = (m.group('title') or '').strip()
            if title:
                out.append(f'*{title}*\n')
            depth += 1
            continue
        if depth > 0 and re.match(r'^:::[ \t]*$', ln):
            depth -= 1
            continue
        if depth > 0:
            ln = re.sub(r'\s*\|\s*(locked|output)\s*$', '', ln)
        out.append(ln)
    return '\n'.join(out)


def preprocess(md: str, path_hint: str = '<unknown>') -> str:
    md = FRONTMATTER.sub('', md, count=1)          # 去掉 YAML frontmatter
    md = CHAPTER_LINK.sub(lambda m: f'- {m.group(1).strip()}', md)  # ChapterLink → 列表项
    md = _dir_tree_to_markdown(md, path_hint)       # dir-tree 容器 → 路径行 + 列表
    md = _steps_to_markdown(md)                     # steps 容器 → 标题行 + 列表
    md = _strip_vue_components(md, path_hint)
    return md


def main():
    files = ordered_files()
    if not files:
        sys.exit('未在 document/ 找到任何 markdown')
    print(f'按阅读顺序收集 {len(files)} 篇 markdown')

    vol_root = {vol: str((DOC / rel).resolve()) for vol, rel in VOLUMES if (DOC / rel).exists()}
    current_vol = None
    parts = []
    reset_warnings()
    for f in files:
        vol = next((v for v, root in vol_root.items() if str(f).startswith(root)), None)
        if vol != current_vol:
            current_vol = vol
            parts.append(f'\n\n<div class="part-break"></div>\n\n# {VOLUME_TITLE.get(vol, vol)}\n\n')
        else:
            parts.append('\n\n<div class="chapter-break"></div>\n\n')
        parts.append(preprocess(f.read_text(encoding='utf-8'), f.relative_to(ROOT).as_posix()))
    assembled = '\n'.join(parts)

    warnings = strip_warnings()
    if warnings:
        print(f'\n⚠ 组件剥离提示 {len(warnings)} 条(不阻断构建):', file=sys.stderr)
        for w in warnings:
            print(f'  {w}', file=sys.stderr)
        print('', file=sys.stderr)

    # pandoc:markdown → html5(目录、代码高亮、raw HTML 保留)
    html = pypandoc.convert_text(
        assembled, 'html5',
        format='markdown+raw_html+yaml_metadata_block+pipe_tables+auto_identifiers+fenced_divs',
        extra_args=[
            '--toc', '--toc-depth=3',
            '--highlight-style=tango',
            '--standalone',
            '--metadata', f'title={META["title"]}',
        ],
    )
    # 把我们的 CSS 挂进 standalone HTML 的 <head>
    css_link = f'<link rel="stylesheet" href="{CSS_FILE.as_uri()}">'
    html = html.replace('</head>', css_link + '</head>', 1)
    # 去掉 pandoc 默认的 <header> 标题块,改用美化封面
    html = re.sub(r'<header[^>]*>.*?</header>', '', html, count=1, flags=re.S)
    html = html.replace('<body>', '<body>' + cover_html(), 1)

    OUT.parent.mkdir(parents=True, exist_ok=True)
    HTML(string=html, base_url=str(ROOT)).write_pdf(str(OUT), stylesheets=[str(CSS_FILE)])
    size = OUT.stat().st_size / 1e6
    print(f'✅ 已生成: {OUT}\n   体积 {size:.1f} MB')


if __name__ == '__main__':
    main()
