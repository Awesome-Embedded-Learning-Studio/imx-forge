#!/usr/bin/env python3
"""ASCII 目录树 → ::: dir-tree 容器(结构化列表)。

为什么要有这个:手画的 ASCII 目录树容易过时,而且中英混排对不齐、手机横滚。
换成 ::: dir-tree 容器后,树是一份 Markdown 列表,GitHub / Typora / pandoc
直接读,站点渲染成带路径头带的目录视图。

用法(默认只打印 diff,不落盘):
  python3 scripts/convert_dir_trees.py document/tutorial/build/01_out_directory_structure.md
  python3 scripts/convert_dir_trees.py --write <文件或目录>...
  python3 scripts/convert_dir_trees.py --write document/tutorial   # 整卷

只转换「无语言标注的围栏代码块,且 ≥2 行树形线」的块;带语言的块是代码/输出,
不碰。树根行(`out/release-latest/`)进容器参数当路径;根行后面跟的 `# 注释`
进 note。条目行的 `# 注释` 或 `— 注释` 保留为列表项文字。

已知的坑(都留了 warning,不静默处理):
  - 根行不是路径形态(比如是 `┌───┐` 框线或 `# WSL2` 注释):整块跳过,人工看。
  - 条目名带空格且无注释分隔:整块跳过。
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

FENCE_RE = re.compile(r'^```(\w*)\n(.*?)^```\s*$', re.S | re.M)
TREE_LINE_RE = re.compile(r'^(?P<prefix>[ │\t]*)(?:[├└]─+|──+)?[ │]?(?P<name>.+?)$', re.S)
# 前缀分两组:indent 是 │ 和空格(每 4 列一级),branch 是 ├── / └── / ──
ENTRY_PREFIX_RE = re.compile(r'^(?P<indent>[ │]*)(?P<branch>[├└]─+|─+)\s*')
ROOT_LINE_RE = re.compile(r'^(?P<path>[\w./@~<>{}*()-]+/?)\s*(?:[#—]+\s*(?P<note>.*))?$')


class Skip(Exception):
    pass


def strip_comment(rest: str) -> tuple[str, str]:
    """把 `name/   # 注释` 或 `name/  — 注释` 切成 (name, note)。没有注释返回 (rest, '')。"""
    # 优先 # 注释(目录树最常见的写法)
    m = re.match(r'^(.*?)(?:\s{2,}|\s+)#\s*(.+)$', rest)
    if m:
        return m.group(1).rstrip(), m.group(2).strip()
    # 其次 — 或 ── 或 ← 之类的说明
    m = re.match(r'^(.*?)\s+[—–←→]+\s*(.+)$', rest)
    if m:
        return m.group(1).rstrip(), m.group(2).strip()
    # `name/ (括号说明)`
    m = re.match(r'^(\S+?)\s+\((.+)\)\s*$', rest)
    if m:
        return m.group(1), m.group(2).strip()
    return rest.rstrip(), ''


def parse_tree(body: str, where: str) -> tuple[str, str, list[tuple[int, str, str]]]:
    """解析一棵树,返回 (root_path, root_note, [(indent, name, note), ...])。
    解析不了抛 Skip。"""
    lines = body.rstrip('\n').splitlines()
    if not lines:
        raise Skip('空块')

    # 跳过开头的框线或纯注释行
    i = 0
    while i < len(lines) and (not lines[i].strip() or lines[i].lstrip().startswith(('#', '┌', '//'))):
        i += 1
    if i >= len(lines):
        raise Skip('没有实质内容')

    root_raw = lines[i].rstrip()
    # 根行可能自己带树形前缀(整块就是一棵从 ┌ 开始的树,没有裸根),这种跳过
    if ENTRY_PREFIX_RE.match(root_raw):
        raise Skip('根行带树形前缀,不是裸路径')
    rm = ROOT_LINE_RE.match(root_raw)
    if not rm:
        raise Skip(f'根行不是路径形态: {root_raw!r}')
    root_path, root_note = rm.group('path'), (rm.group('note') or '').strip()
    i += 1

    entries: list[tuple[int, str, str]] = []
    for raw in lines[i:]:
        if not raw.strip():
            continue
        if raw.lstrip().startswith('```'):
            continue
        m = ENTRY_PREFIX_RE.match(raw)
        if not m:
            # `│   ...` 这种 tree 命令的省略行:只有缩进没有枝干,当同级省略项
            m2 = re.match(r'^(?P<indent>[ │]+)\.{3}\s*$', raw)
            if m2:
                level = len(m2.group('indent')) // 4
                entries.append((level, '…', ''))
            # 其余是根行下面的说明段(比如「共 4 个文件」),不进列表
            continue
        rest = raw[m.end():]
        # 计算缩进:每个 │/空格 列 = 1 级;├└ 不算
        indent = len(m.group('indent').replace('\t', '  '))
        # 每级树形线是 4 列(│   / 空格×4),折成层级
        level = indent // 4
        name, note = strip_comment(rest)
        if not name:
            continue
        # `sh -> busybox` 是符号链接(tree 命令输出),箭头是名字的一部分
        if ' -> ' in name:
            name = name.replace(' -> ', ' → ')
        # 条目名带空格且没有注释分隔,大概率是说明文字不是目录项
        elif ' ' in name and not name.endswith(('/', '*')) and not re.search(r'[.*]', name):
            raise Skip(f'条目名带空格: {name!r}')
        entries.append((level, name, note))

    if not entries:
        raise Skip('没有条目')
    # 层级归一化(可能从 1 开始)
    base = min(e[0] for e in entries)
    entries = [(lv - base, n, nt) for lv, n, nt in entries]
    return root_path, root_note, entries


def to_container(root_path: str, root_note: str, entries: list[tuple[int, str, str]]) -> str:
    head = f'::: dir-tree {root_path}' + (f' {root_note}' if root_note else '')
    out = [head]
    for level, name, note in entries:
        bullet = '  ' * level + '- '
        text = f'`{name}`' if not name.startswith('`') else name
        if note:
            text += f' — {note}'
        out.append(bullet + text)
    out.append(':::')
    return '\n'.join(out)


def looks_like_tree(body: str) -> bool:
    """无语言块里 ≥2 行带树形线,才算目录树。"""
    n = 0
    for ln in body.splitlines():
        if ENTRY_PREFIX_RE.match(ln):
            n += 1
    return n >= 2


def inside_container(src: str, pos: int) -> bool:
    """pos 之前最近的 ::: 行是 open 还是 close。是 open 说明块嵌在别的容器里
    (details/tip 等),转出来的 ::: close 会和外层串对,跳过让作者处理。"""
    depth = 0
    for ln in src[:pos].splitlines():
        if re.match(r'^:::\s*$', ln):
            depth -= 1
        elif re.match(r'^:::\s+(?!dir-tree\b)\S', ln):
            depth += 1
    return depth > 0


def convert_text(src: str, where: str, warnings: list[str]) -> tuple[str, int]:
    count = 0

    def repl(m: re.Match) -> str:
        nonlocal count
        lang, body = m.group(1), m.group(2)
        if lang or not looks_like_tree(body):
            return m.group(0)
        if inside_container(src, m.start()):
            warnings.append(f'{where}: 跳过(line {src[:m.start()].count(chr(10)) + 1}): 嵌在其他 ::: 容器里,请手工处理')
            return m.group(0)
        try:
            root_path, root_note, entries = parse_tree(body, where)
        except Skip as e:
            warnings.append(f'{where}: 跳过(line {src[:m.start()].count(chr(10)) + 1}): {e}')
            return m.group(0)
        count += 1
        return to_container(root_path, root_note, entries)

    def repl_keep_blank(m: re.Match) -> str:
        r = repl(m)
        # FENCE_RE 的 \s*$ 把围栏后的空行一起吞了;替换块末尾补回同样的空行数,
        # 不然 ::: 会贴到下一段正文上。
        if r != m.group(0):
            trailing = m.group(0)[m.group(0).index('```', 4) + 3:]
            return r + trailing
        return r

    out = FENCE_RE.sub(repl_keep_blank, src)
    return out, count




def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('paths', nargs='+', help='要处理的 .md 文件或目录')
    ap.add_argument('--write', action='store_true', help='写回文件(默认只打印)')
    ap.add_argument('--quiet', action='store_true', help='不打印每块的转换结果')
    args = ap.parse_args()

    files: list[Path] = []
    for p in args.paths:
        p = Path(p)
        if p.is_dir():
            files.extend(sorted(p.rglob('*.md')))
        else:
            files.append(p)

    warnings: list[str] = []
    total = 0
    for f in files:
        src = f.read_text(encoding='utf-8')
        out, n = convert_text(src, f.as_posix(), warnings)
        total += n
        if not n:
            continue
        if args.write:
            f.write_text(out, encoding='utf-8')
            if not args.quiet:
                print(f'\n===== {f} ({n} 块) 已写回')
        elif not args.quiet:
            print(f'\n===== {f} ({n} 块)')
            import difflib
            sys.stdout.writelines(difflib.unified_diff(
                src.splitlines(True), out.splitlines(True),
                fromfile=f.as_posix(), tofile=f.as_posix() + ' (new)', n=1))

    print(f'\n共转换 {total} 块,{len(warnings)} 块跳过', file=sys.stderr)
    for w in warnings:
        print(f'  {w}', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
