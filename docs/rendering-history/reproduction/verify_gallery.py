import json,pathlib,re,hashlib
from PIL import Image
p=pathlib.Path(__file__).resolve().parents[1]
m=json.loads((p/'manifest.json').read_text(encoding='utf-8'))
assert m and [r['index'] for r in m]==list(range(1,len(m)+1))
assert all(Image.open(p/r['image']).size==(r['width'],r['height'])==(1920,1080) for r in m)
for r in m:
    if 'window_image' in r:
        assert (p/r['window_image']).is_file()
    else:
        assert r.get('capture_area') == 'client', r['image']
assert all(Image.open(p/name).size==(3840,1152) for name in ('cornell-comparison.png','dust2-comparison.png','color-bleeding-comparison.png','dust2-materials-comparison.png'))
assert all(hashlib.sha256((p/r['image']).read_bytes()).hexdigest()==r['sha256'] for r in m)
s=(p/'index.html').read_text(encoding='utf-8')
assert all((p/x).exists() for x in re.findall(r'(?:src|href)="([^"]+)"',s) if x)
(pathlib.Path(__file__).parent/'gallery-check.js').write_text(re.search(r'<script>(.*?)</script>',s,re.S).group(1),encoding='utf-8')
print(f'Verified {len(m)} image dimensions, SHA-256 hashes, and all gallery file links')
