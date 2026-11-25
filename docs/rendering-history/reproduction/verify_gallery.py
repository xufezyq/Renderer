import json,pathlib,re,hashlib
from PIL import Image
p=pathlib.Path(__file__).resolve().parents[1]
m=json.loads((p/'manifest.json').read_text(encoding='utf-8'))
assert len(m)==13
assert all(Image.open(p/r['image']).size==(800,450) for r in m)
assert all(hashlib.sha256((p/r['image']).read_bytes()).hexdigest()==r['sha256'] for r in m)
s=(p/'index.html').read_text(encoding='utf-8')
assert all((p/x).exists() for x in re.findall(r'(?:src|href)="([^"]+)"',s) if x)
(pathlib.Path(__file__).parent/'gallery-check.js').write_text(re.search(r'<script>(.*?)</script>',s,re.S).group(1),encoding='utf-8')
print('Verified 13 image dimensions, SHA-256 hashes, and all gallery file links')
