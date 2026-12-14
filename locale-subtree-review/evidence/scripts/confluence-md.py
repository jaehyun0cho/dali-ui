import re, sys
src, dst = sys.argv[1], sys.argv[2]
lines = open(src, encoding='utf-8').read().split('\n')
# 1) the page title goes to the Confluence title field: drop the H1 and its blank line
assert lines[0].startswith('# ') and lines[1] == ''
title = lines[0][2:]
lines = lines[2:]
out, in_fence = [], False
is_item = lambda l: re.match(r'^(- |\d+\. )', l) is not None
for l in lines:
    if l.startswith('```'):
        in_fence = not in_fence
        out.append(l); continue
    if not in_fence:
        # 2) nested list items: 2-space indent -> 4-space (old Markdown parsers need 4)
        m = re.match(r'^  (- .*)$', l)
        if m:
            l = '    ' + m.group(1)
        # 3) a list must not follow a paragraph or heading without a blank line
        if is_item(l) and out and out[-1] != '' and not is_item(out[-1]) and not out[-1].startswith('    - '):
            out.append('')
    out.append(l)
assert not in_fence
open(dst, 'w', encoding='utf-8').write('\n'.join(out))
print('title:', title)
