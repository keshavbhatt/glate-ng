#!/bin/sh
# Runs the kit's layout check (ds/check-layout.js) over every Glate mock page, in light and
# dark, at 10 and 13 pt, in a 1100 by 680 and a 1024 by 640 window, and at 150% Size of text and
# controls. Prints each finding once with the states it shows in. Usage: gl/check.sh [page ...]
cd "$(dirname "$0")/.." || exit 1
prof=$(mktemp -d)
pages=${*:-$(ls *.html | grep -v '^index' | sed 's/\.html$//')}
for p in $pages; do for state in "light&size=10&win=1100" "dark&size=10&win=1100" "light&size=13&win=1024" "dark&size=13&win=1024" "dark&size=10&win=1024&scale=150"; do
  google-chrome-stable --headless=new --user-data-dir="$prof" --window-size=1464,2000 --virtual-time-budget=3000 --dump-dom \
    "file://$PWD/$p.html?audit=1&theme=$state" 2>/dev/null |
    python3 -c "
import sys,re,html
s=sys.stdin.read(); m=re.search(r'<pre id=\"audit\">(.*?)</pre>',s,re.S)
if not m: print('$p\tNO AUDIT OUTPUT\t$state')
else:
    for l in html.unescape(m.group(1)).split('\n'):
        if l.strip(): print('$p\t'+l+'\t$state')"
done; done | python3 -c "
import sys,collections
d=collections.OrderedDict()
for l in sys.stdin:
    p,f,s=l.rstrip('\n').split('\t'); d.setdefault((p,f),[]).append(s)
for (p,f),s in d.items(): print(p+': '+f+'  ['+(str(len(s))+' states' if len(s)>2 else ', '.join(s))+']')
print('findings:',len(d))"
rm -rf "$prof"
