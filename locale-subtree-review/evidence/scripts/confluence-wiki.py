import re, sys
src, dst = sys.argv[1], sys.argv[2]
IMAGES = ['api-classes.png', 'internal-structure.png', 'set-view-locale.png',
          'app-locale-change.png', 'move-detach-reattach.png']
WIDTH = 1000

def esc(t, table=False):
    # wiki markup reads [ ] as a link, { } as a macro, ! as an image; | splits table cells
    t = re.sub(r'([\[\]{}!])', r'\\\1', t)
    return t.replace('|', '\\|') if table else t

def inline(t, table=False):
    t = re.sub(r'\*\*(.+?)\*\*', r'*\1*', t)          # bold (no * inside inline code here)
    parts = re.split(r'(`[^`]*`)', t)
    return ''.join('{{' + esc(p[1:-1], table) + '}}' if p.startswith('`') else esc(p, table)
                   for p in parts)

lines = open(src, encoding='utf-8').read().split('\n')
out, i, img, in_table = [], 0, 0, False
while i < len(lines):
    l = lines[i]
    if l.startswith('```'):
        lang = l[3:].strip()
        j = i + 1
        while not lines[j].startswith('```'):
            j += 1
        if lang == 'mermaid':
            out.append(f'!{IMAGES[img]}|width={WIDTH}!'); img += 1
        else:
            out.append('{code:language=%s}' % lang if lang else '{code}')
            out.extend(lines[i + 1:j])
            out.append('{code}')
        i = j + 1; continue
    if l.startswith('|'):
        cells = [c.strip() for c in l.strip().strip('|').split('|')]
        if all(re.fullmatch(r':?-{3,}:?', c) for c in cells):
            i += 1; continue                                # markdown separator row
        if not in_table:
            out.append('||' + '||'.join(inline(c, True) for c in cells) + '||')
        else:
            out.append('|' + '|'.join(inline(c, True) for c in cells) + '|')
        in_table = True; i += 1; continue
    in_table = False
    m = re.match(r'^(#{2,6}) (.*)$', l)
    if m:
        out.append(f'h{len(m.group(1))}. ' + inline(m.group(2)))
    elif re.match(r'^    - ', l):
        out.append('** ' + inline(l[6:]))
    elif l.startswith('- '):
        out.append('* ' + inline(l[2:]))
    elif re.match(r'^\d+\. ', l):
        out.append('# ' + inline(re.sub(r'^\d+\. ', '', l)))
    else:
        out.append(inline(l))
    i += 1
assert img == len(IMAGES), img
# wiki markup: a single newline is a line break, an empty line inside a list breaks the list
text = re.sub(r'\n{3,}', '\n\n', '\n'.join(out)).strip() + '\n'
open(dst, 'w', encoding='utf-8').write(text)
print('images', img)
