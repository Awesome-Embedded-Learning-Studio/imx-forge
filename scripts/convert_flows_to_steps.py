#!/usr/bin/env python3
"""线性 flowchart → ::: steps 容器。

只处理「一条路走到底」的图:节点 A --> B --> C,没有分叉、汇合、subgraph、边上带字。
节点标签写成 标题<br/>· 要点1<br/>· 要点2 的,要点合成一句说明;只有一个 标题 的,
说明留空。第三个字段(标记)脚本猜不出来,转换后人工补。

带 branch / subgraph / 多源 的图不在射程,跳过并提示。

用法(默认只打印 diff):
  python3 scripts/convert_flows_to_steps.py <文件或目录>...
  python3 scripts/convert_flows_to_steps.py --write --quiet document/engineering/scripts
"""
from __future__ import annotations

import argparse
import difflib
import re
import sys
from pathlib import Path

FENCE = re.compile(r'^```mermaid\n(.*?)^```\s*$', re.S | re.M)
NODE = re.compile(r'^\s*(\w+)\s*(?:\[|\(|\{\[|\(\[|\(\(|\[\[)(.*?)(?:\]|\)|\]\}|\]\)|\)\)|\]\])\s*(?=$|-->)', re.M)
# 兼容人家写过的几种形状:A["x"] A(["x"]) A(["x"]) A(["/x/"]) A(["x"])
NODE_ANY = re.compile(r'^\s*(?P<id>\w+)\s*(?P<shape>\[\[|\[\(|\(\[|\(\(|\[)(?P<label>.*?)(?P<end>\]\]|\)\]|\]\)|\)\)|\])(?=\s*(?:$|-->|-->))', re.M)
EDGE = re.compile(r'^\s*(\w+)\s*(?:-->|-\.->|==>)\s*(\w+)\s*$', re.M)
TITLE_AND_POINTS = re.compile(r'^(?P<title>[^<]+?)(?:<br/>(?P<rest>.*))?$', re.S)


class Skip(Exception):
    pass


def parse_label(label: str) -> tuple[str, str]:
    """'标题<br/>· 要点1<br/>· 要点2' → ('标题', '要点1;要点2')。要点里的 · 前缀去掉。"""
    label = label.strip().strip('"')
    m = TITLE_AND_POINTS.match(label)
    if not m:
        return label, ''
    title = m.group('title').strip()
    rest = (m.group('rest') or '').strip()
    points = []
    for part in rest.split('<br/>'):
        part = re.sub(r'^\s*[·•\-\─]+\s*', '', part).strip()
        if part and part not in ('─', '-'):
            points.append(part)
    return title, ';'.join(points)


def convert(src: str) -> str:
    lines = [ln for ln in src.strip().split('\n') if ln.strip()]
    if not lines[0].strip().startswith(('flowchart', 'graph')):
        raise Skip('不是 flowchart')
    body = '\n'.join(lines[1:])
    if re.search(r'\w+\s*\{', body) or 'subgraph' in body or re.search(r'&', body):
        raise Skip('有分支/subgraph/多源')
    if '-- "' in body or '--|' in body or '|--' in body:
        raise Skip('边上有标签')

    nodes: dict[str, tuple[str, str, str]] = {}
    for m in NODE_ANY.finditer(body):
        nid, shape, label = m.group('id'), m.group('shape'), m.group('label')
        title, points = parse_label(label)
        # 形状 → 标记:([ ]) 体育场当 output;{ } 菱形不该出现在这里(上面已 Skip)
        flag = 'output' if shape in ('([', '([', '((') else ''
        nodes[nid] = (title, points, flag)
    edges = EDGE.findall(body)
    if len(edges) < 2:
        raise Skip(f'边太少({len(edges)})')
    # 按边连成一条链
    nxt = {a: b for a, b in edges}
    if len(nxt) != len(edges):
        raise Skip('一个节点有多个出边')
    heads = [n for n in nodes if n not in nxt.values()]
    if len(heads) != 1:
        raise Skip(f'起点不止一个({heads})')
    chain = [heads[0]]
    while chain[-1] in nxt:
        chain.append(nxt[chain[-1]])
    if len(chain) != len(nodes):
        raise Skip(f'链长 {len(chain)} != 节点数 {len(nodes)}')

    out = ['::: steps']
    for nid in chain:
        title, points, flag = nodes[nid]
        line = f'- {title}'
        if points:
            line += f' | {points}'
        if flag:
            line += f' | {flag}'
        out.append(line)
    out.append(':::')
    return '\n'.join(out)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('paths', nargs='+')
    ap.add_argument('--write', action='store_true')
    ap.add_argument('--quiet', action='store_true')
    args = ap.parse_args()
    files: list[Path] = []
    for t in args.paths:
        p = Path(t)
        files.extend(sorted(p.rglob('*.md')) if p.is_dir() else [p])

    warnings: list[str] = []
    total = 0
    for f in files:
        src = f.read_text(encoding='utf-8')
        def repl(m: re.Match) -> str:
            nonlocal total
            try:
                r = convert(m.group(1))
            except Skip as e:
                warnings.append(f'{f}:{src[:m.start()].count(chr(10)) + 1}: {e}')
                return m.group(0)
            total += 1
            return r
        out = FENCE.sub(repl, src)
        n = sum(1 for _ in FENCE.finditer(src)) - sum(1 for _ in FENCE.finditer(out))
        if not n:
            continue
        if args.write:
            f.write_text(out, encoding='utf-8')
            if not args.quiet:
                print(f'===== {f} ({n} 块) 已写回')
        elif not args.quiet:
            print(f'===== {f} ({n} 块)')
            sys.stdout.writelines(difflib.unified_diff(src.splitlines(True), out.splitlines(True), fromfile=f.as_posix(), tofile=f.as_posix() + ' (new)', n=1))
    print(f'\n共转换 {total} 块,{len(warnings)} 块跳过', file=sys.stderr)
    for w in warnings:
        print(f'  {w}', file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
