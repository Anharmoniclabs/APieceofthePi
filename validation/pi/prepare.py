"""Build disjoint Simple English Wikipedia article sets from the existing dump."""
import bz2, hashlib, json, re, unicodedata, xml.etree.ElementTree as ET
from pathlib import Path
import numpy as np

src = Path('./simplewiki-latest-pages-articles-multistream.xml.bz2')
def clean(t):
    t = re.split(r'(?im)^==+\s*(references|other websites|related pages|notes|sources|external links)\s*==+',t)[0]
    t = re.sub(r"<!--.*?-->|<ref[^>]*/>|<ref\b.*?</ref>|\{\|.*?\|\}",' ',t,flags=re.S|re.I)
    for _ in range(5):
        t = re.sub(r'\{\{[^{}]*\}\}|\[\[(?:File|Category|Image):[^\[\]]*\]\]',' ',t,flags=re.I)
        t = re.sub(r'\[\[(?:[^\[\]]*\|)?([^\[\]]*)\]\]',r'\1',t)
    t = re.sub(r"<[^>]+>|\[https?[^\]]*\]|'{2,}|={2,}",' ',t)
    t = unicodedata.normalize('NFKD',t).encode('ascii','ignore').decode()
    return ' '.join(t.split())[:10000]

parts = dict(train=[], dev=[], test=[])
ids = {k:[] for k in parts}
seen=set()
with bz2.open(src,'rb') as f:
    for _,page in ET.iterparse(f,events=['end']):
        if not page.tag.endswith('}page'):continue
        if page.findtext('{*}ns')=='0' and page.find('{*}redirect') is None:
            t = clean(page.findtext('{*}revision/{*}text') or '')
            key = hashlib.sha256(t.lower().encode()).hexdigest()
            if len(t)>=512 and key not in seen and not t.lower().startswith('#redirect'):
                seen.add(key)
                k = ('dev','test')[int(key[:8],16)%10] if int(key[:8],16)%10<2 else 'train'
                parts[k].append(t)
                ids[k].append([page.findtext('{*}id'),key])
        page.clear()
        if len(seen)>=2600:break
if min(map(len,parts.values()))<100: raise RuntimeError('insufficient data')
# Space plus printable ASCII. Store offsets so no context crosses an article boundary.
arrays={}
for k,docs in parts.items():
    data=np.frombuffer(''.join(docs).encode(),np.uint8)
    if data.min()<32 or data.max()>126: raise ValueError('non-ASCII control')
    arrays[k]=data-32
    arrays[k+'_offsets']=np.cumsum([0]+list(map(len,docs)))
    print(k,len(docs),len(data))
np.savez_compressed('data.npz',**arrays)
Path('articles.json').write_text(json.dumps(dict(source=src.name,articles=ids),indent=1))
