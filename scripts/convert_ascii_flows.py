#!/usr/bin/env python3
"""ASCII 框线流程图 → Mermaid flowchart(纵向堆叠款)。

只处理最常见的形态:若干个 ┌──┐ 框纵向堆叠,框之间用 │ 和 ↓ 连,框里第一行是标题,
后面 `- xxx` / `├─ xxx` / `· xxx` 是要点。每个框转成一个 Mermaid 节点,要点进
<br/> 列表,箭头按堆叠顺序。横向并列、分支、泳道等复杂形态不在射程,跳过并警告。

用法(默认只打印 diff):
  python3 scripts/convert_ascii_flows.py <文件或目录>...
  python3 scripts/convert_ascii_flows.py --write --quiet document/engineering/scripts
"""
from __future__ import annotations

import argparse
import difflib
import re
import sys
from pathlib import Path

FENCE_RE = re.compile(r'^```(\w*)\n(.*?)^```\s*$', re.S | re.M)
BOX_TOP = re.compile(r'^\s*[┌╭][─═]+[┐╮]\s*$')
BOX_BOTTOM = re.compile(r'^\s*[└╰][─═]+[┘╯]\s*$')
BOX_LINE = re.compile(r'^\s*[│║]\s*(.*?)\s*[│║]\s*$')
ARROW_DOWN = re.compile(r'^\s*[│]\s*$|^\s*[▼↓]\s*$|^\s*[│\s]+[▼↓]?\s*$')
BULLET = re.compile(r'^\s*(?:[-•·]\s*|[├└]─+\s*|─+\s*)?(.*)$')


class Skip(Exception):
    pass


def parse_box(lines: list[str], i: int) -> tuple[str, list[str], int]:
    """从 lines[i](BOX_TOP)解析一个框,返回 (标题, 要点, 下一个下标)。"""
    i += 1
    body: list[str] = []
    while i < len(lines) and not BOX_BOTTOM.match(lines[i]):
        m = BOX_LINE.match(lines[i])
        if not m:
            raise Skip(f'框内行不是 │ xxx │ 形态: {lines[i]!r}')
        text = m.group(1).rstrip()
        if text.strip():
            body.append(text)
        i += 1
    if i >= len(lines):
        raise Skip('框没有闭合')
    i += 1  # 跳过底边
    if not body:
        raise Skip('空框')
    title = BULLET.match(body[0]).group(1).strip()
    points = [BULLET.match(b).group(1).strip() for b in body[1:]]
    points = [p for p in points if p]
    return title, points, i


def convert_block(body: str) -> str:
    """把一个纵向堆叠的 ASCII 图转成 Mermaid。解析不了抛 Skip。"""
    lines = body.rstrip('\n').splitlines()
    boxes: list[tuple[str, list[str]]] = []
    i = 0
    n = len(lines)
    while i < n:
        ln = lines[i]
        if not ln.strip():
            i += 1
            continue
        if BOX_TOP.match(ln):
            title, points, i = parse_box(lines, i)
            boxes.append((title, points))
            continue
        # 框之间只允许连接线(│ ↓ 空白)
        if ARROW_DOWN.match(ln) or re.match(r'^\s*[│▼↓\s]+$', ln):
            i += 1
            continue
        # 框旁边的说明(如 "[全部通过]")在这一行右侧,忽略即可;其他文字不认
        raise Skip(f'框外有不认识的行: {ln!r}')
    if len(boxes) < 2:
        raise Skip(f'只有 {len(boxes)} 个框,不够成图')
    # 有横向并列(同一行两个 ┌)的,parse_box 会把第二个框的内容吃进第一个,靠 box 数判断不出来,
    # 用原文字符判断:一行里出现两次 ┌ 或 ┐ 就是并列
    for ln in lines:
        if ln.count('┌') > 1 or ln.count('┐') > 1:
            raise Skip('有横向并列的框,不在射程')
        if '┬' in ln or '┴' in ln or '┼' in ln:
            raise Skip('有分叉/汇合线,不在射程')
    return to_mermaid(boxes)


def _esc(s: str) -> str:
    return s.replace('"', '#quot;').replace('<', '&lt;').replace('>', '&gt;')


def to_mermaid(boxes: list[tuple[str, list[str]]]) -> str:
    out = ['```mermaid', 'flowchart TD']
    ids = []
    for k, (title, points) in enumerate(boxes):
        nid = f'N{k}'
        ids.append(nid)
        label = _esc(title)
        if points:
            label += '<br/>' + '<br/>'.join('· ' + _esc(p) for p in points)
        shape = f'"{label}"'
        out.append(f'    {nid}[{shape}]')
    for a, b in zip(ids, ids[1:]):
        out.append(f'    {a} --> {b}')
    out.append('```')
    return '\n'.join(out)


def looks_like_stacked_boxes(body: str) -> bool:
    tops = sum(1 for ln in body.splitlines() if BOX_TOP.match(ln))
    return tops >= 2


def convert_text(src: str, where: str, warnings: list[str]) -> tuple[str, int]:
    count = 0

    def repl(m: re.Match) -> str:
        nonlocal count
        lang, body = m.group(1), m.group(2)
        if lang or not looks_like_stacked_boxes(body):
            return m.group(0)
        try:
            mermaid = convert_block(body)
        except Skip as e:
            warnings.append(f'{where}:{src[:m.start()].count(chr(10)) + 1}: {e}')
            return m.group(0)
        count += 1
        return mermaid

    return FENCE_RE.sub(repl, src), count


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('paths', nargs='+')
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--quiet', action='store_true')
    args = ap.parse_args()

    files: list[Path] = []
    for p in args.paths:
        p = Path(p)
        files.extend(sorted(p.rglob('*.md')) if p.is_dir() else [p])

    warnings: list[str] = []
    total = 0
    for f in files:
        src = f.read_text(encoding='utf-8')
        out, n = convert_text(src, f.as_posix(), warnings)
        if not n:
            continue
        total += n
        if args.write:
            f.write_text(out, encoding='utf-8')
            if not args.quiet:
                print(f'===== {f} ({n} 块) 已写回')
        elif not args.quiet:
            print(f'===== {f} ({n} 块)')
            sys.stdout.writelines(difflib.unified_diff(
                src.splitlines(True), out.splitlines(True),
                fromfile=f.as_posix(), tofile=f.as_posix() + ' (new)', n=1))

    print(f'\n共转换 {total} 块,{len(warnings)} 块跳过', file=sys.stderr)
    for w in warnings:
        print(f'  {w}', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
