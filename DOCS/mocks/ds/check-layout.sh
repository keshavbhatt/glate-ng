#!/bin/sh
# Runs ds/check-layout.js over every design-system page in each theme, mood and text size.
# Prints each finding once with the states it shows in. Usage: mocks/ds/check-layout.sh [page ...]
cd "$(dirname "$0")/.." || exit 1
prof=$(mktemp -d)
pages=${*:-"ds-foundations ds-components ds-patterns ds-invoicedesk ds-pdfsumo ds-omnidict"}
for p in $pages; do for mood in refined stage; do for theme in light dark; do for size in 10 11 13; do
  google-chrome-stable --headless=new --user-data-dir="$prof" --window-size=1464,2000 --virtual-time-budget=3000 --dump-dom \
    "file://$PWD/$p.html?audit=1&mood=$mood&theme=$theme&size=$size" 2>/dev/null |
    python3 -c "
import sys,re,html
s=sys.stdin.read(); m=re.search(r'<pre id=\"audit\">(.*?)</pre>',s,re.S)
if not m: print('$p\tNO AUDIT OUTPUT\t$mood/$theme/$size')
else:
    for l in html.unescape(m.group(1)).split('\n'):
        if l.strip(): print('$p\t'+l+'\t$mood/$theme/$size')"
done; done; done; done | python3 -c "
import sys,collections
d=collections.OrderedDict()
for l in sys.stdin:
    p,f,s=l.rstrip('\n').split('\t'); d.setdefault((p,f),[]).append(s)
for (p,f),s in d.items(): print(p+': '+f+'  ['+(str(len(s))+' states' if len(s)>3 else ', '.join(s))+']')
print('findings:',len(d))"
rm -rf "$prof"
