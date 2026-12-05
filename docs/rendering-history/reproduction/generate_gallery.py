from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import json, html, hashlib

out=Path(__file__).resolve().parents[1]
records=json.loads((out/'manifest.json').read_text(encoding='utf-8'))
regular=r'C:\Windows\Fonts\msyh.ttc'
bold=r'C:\Windows\Fonts\msyhbd.ttc'
def font(size, strong=False): return ImageFont.truetype(bold if strong else regular,size)

W=2016; gap=24; cardw=640; cardh=465; top=156
canvas=Image.new('RGB',(W,top+((len(records)+2)//3)*cardh+32),(16,20,29))
d=ImageDraw.Draw(canvas)
d.text((24,22),'FortuneRenderer · 渲染器演进',font=font(36,True),fill='#f3f6fa')
d.text((24,78),'从基础图元到玻璃折射',font=font(20),fill='#a7b2c4')
last_date=records[-1]['date'].replace('-', '.')
d.text((24,112),f'2026.09.19 — {last_date}   ·   统一 1920 × 1080   ·   康奈尔盒使用统一双球布局',font=font(16),fill='#8390a4')
for i,r in enumerate(records):
    x=24+(i%3)*(cardw+gap); y=top+(i//3)*cardh
    d.rounded_rectangle((x,y,x+cardw,y+cardh-20),radius=12,fill='#1b2332')
    im=Image.open(out/r['image']).convert('RGB').resize((cardw,360),Image.Resampling.LANCZOS)
    canvas.paste(im,(x,y))
    d.text((x+14,y+372),f"{r['index']:02d}  {r['title']}",font=font(21,True),fill='#f3f6fa')
    d.text((x+14,y+409),f"{r['date']}  ·  {r['commit'][:7]}",font=font(17),fill='#91abc8')
canvas.save(out/'overview.png')

comparisons = [
    ('cornell-comparison.png', (5, 9), ('几何与法线', '光源与阴影')),
    ('dust2-comparison.png', (8, 11), ('Dust2 · 法线', 'Dust2 · 多光源')),
    ('dust2-materials-comparison.png', (16, 17), ('Dust2 新材质 · 仅直接光照', 'Dust2 新材质 · 直接光照 + 间接光照')),
    ('color-bleeding-comparison.png', (14, 15), ('红蓝墙 · 仅直接光照', '红蓝墙 · 直接光照 + 间接光照')),
]
for filename, indices, labels in comparisons:
    width, height = records[0]['width'], records[0]['height']
    header = 72
    pair = Image.new('RGB', (2 * width, height + header), '#10141d')
    draw = ImageDraw.Draw(pair)
    for col, (index, label) in enumerate(zip(indices, labels)):
        draw.text((col * width + 24, 13), label, font=font(32), fill='white')
        with Image.open(out / records[index - 1]['image']) as frame:
            pair.paste(frame, (col * width, header))
    pair.save(out / filename)

for r in records:
    r['sha256']=hashlib.sha256((out/r['image']).read_bytes()).hexdigest()
(out/'manifest.json').write_text(json.dumps(records,ensure_ascii=False,indent=2),encoding='utf-8')
cards=[]
for i,r in enumerate(records):
    esc=html.escape
    original_link=(f'<p><a href="{r["original_image"]}">查看修复前原图</a> · <a href="{r["patch"]}">查看修复补丁</a></p>' if r.get('original_image') and r.get('patch') else '')
    if r.get('saved_scene', '').startswith('reproduction/'):
        original_link += f'<p><a href="{esc(r["saved_scene"])}">下载重建场景 XML</a></p>'
    window_link = f'<a href="{esc(r["window_image"])}">查看完整窗口截图</a> · ' if r.get('window_image') else ''
    cards.append(f'''<article><button class="shot" onclick="show({i})" aria-label="放大：{esc(r['title'])}"><img src="{r['image']}" width="{r['width']}" height="{r['height']}" alt="{esc(r['title'])}"></button><div class="info"><div class="meta">{r['index']:02d} / {r['date']} / <code>{r['commit'][:7]}</code></div><h2>{esc(r['title'])}</h2><p>{esc(r['description'])}</p><div class="meta">场景：{esc(r['scene'])}</div>{original_link}<details><summary>提交与运行信息</summary><p>{esc(r['message'])}</p><code>{esc(r['window_title'])}</code><p>{window_link}<a href="{r['image']}" download>保存原图</a></p></details></div></article>''')
data=json.dumps(records,ensure_ascii=False).replace('</',r'<\/')
page='''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>FortuneRenderer · 渲染器演进</title><style>
*{box-sizing:border-box}body{margin:0;background:#10141d;color:#f3f6fa;font-family:"Microsoft YaHei",system-ui,sans-serif}main{max-width:1500px;margin:auto;padding:48px 28px}h1{font-size:clamp(28px,4vw,48px);margin:10px 0 18px}header p{color:#a7b2c4;line-height:1.8;max-width:1000px}.label{letter-spacing:3px;color:#90b9e8;font-size:13px}.links{margin:24px 0 32px;display:flex;gap:24px;flex-wrap:wrap}a{color:#9bc8ff}section{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:24px}article{background:#1b2332;border:1px solid #2b3548;border-radius:14px;overflow:hidden}.shot{display:block;width:100%;padding:0;border:0;background:black;cursor:zoom-in}.shot img{display:block;width:100%;height:auto}.info{padding:20px}.meta{font-size:12px;color:#91abc8;overflow-wrap:anywhere}h2{font-size:19px;line-height:1.5;margin:10px 0}p{font-size:14px;line-height:1.8;color:#c4ccda}details{margin-top:16px;font-size:13px}summary{cursor:pointer;color:#a1c9f6}code{font-family:Consolas,monospace}aside{border-left:3px solid #668bb9;padding-left:20px;margin-top:34px;color:#a7b2c4;font-size:14px;line-height:1.9}dialog{background:#10141d;color:white;border:1px solid #465572;border-radius:12px;max-width:96vw;padding:16px}dialog::backdrop{background:#000d}dialog img{display:block;max-width:88vw;max-height:72vh;width:auto;height:auto;margin:auto}dialog .bar{display:flex;gap:16px;align-items:center;justify-content:space-between;margin-bottom:14px}dialog button{background:#253954;color:white;border:1px solid #587494;border-radius:6px;padding:8px 14px;cursor:pointer}#caption{text-align:center;font-size:14px;margin-top:14px}@media(max-width:1050px){section{grid-template-columns:repeat(2,minmax(0,1fr))}}@media(max-width:650px){section{grid-template-columns:1fr}main{padding:28px 16px}}
</style><main><header><div class="label">FORTUNERENDERER / DEVELOPMENT HISTORY</div><h1>从图元到玻璃折射</h1><p>'''+str(len(records))+''' 张 1920 × 1080 原生渲染。康奈尔盒各阶段共用相机、房间与落地双球。点开图片可用方向键切换。</p><nav class="links"><a href="overview.png">查看整张演进总览</a><a href="dust2-materials-comparison.png">Dust2 新材质直接光与间接光</a><a href="color-bleeding-comparison.png">红蓝墙直接光与间接光</a><a href="cornell-comparison.png">康奈尔盒几何与光照</a><a href="dust2-comparison.png">Dust2 同视角对比</a><a href="README.md">查看截图说明</a><a href="manifest.json">查看提交与截图清单</a></nav></header><section>'''+''.join(cards)+'''</section><aside>第 01 张是独立三角形重建。第 05、09、10、12 张用历史渲染器重建参考布局，分别保留对应阶段的法线、光源和材质着色。第 08 张与第 11 张共用 Dust2 的相机与模型。第 09–11 张已重新布光。第 14–17 张分别比较红蓝墙与 Dust2 新材质的直接光和间接光。第 18、19 张展示康奈尔盒与 Dust2 街景中的导体镜面球，第 20、21 张展示相同机位下折射率 1.52 的玻璃球。计时来自本次运行的窗口标题。</aside></main><dialog id="viewer"><div class="bar"><button onclick="move(-1)">← 上一张</button><button onclick="viewer.close()">关闭 Esc</button><button onclick="move(1)">下一张 →</button></div><img id="large" alt=""><div id="caption"></div></dialog><script>
const records='''+data+''';let current=0;const viewer=document.getElementById('viewer');function show(i){current=(i+records.length)%records.length;const r=records[current];document.getElementById('large').src=r.image;document.getElementById('large').alt=r.title;document.getElementById('caption').textContent=`${r.index.toString().padStart(2,'0')} / ${records.length} · ${r.title} · ${r.date} · ${r.commit.slice(0,7)}`;if(!viewer.open)viewer.showModal()}function move(n){show(current+n)}document.addEventListener('keydown',e=>{if(!viewer.open)return;if(e.key==='ArrowLeft')move(-1);if(e.key==='ArrowRight')move(1)});viewer.addEventListener('click',e=>{if(e.target===viewer)viewer.close()});</script></html>'''
(out/'index.html').write_text(page,encoding='utf-8')
rows=['# FortuneRenderer 阶段成果截图', '',
      f'{len(records)} 张原生 1920×1080 截图，按图元、场景、光源、材质和间接光照排列。',
      '', '[离线图集](index.html) · [总览](overview.png) · [红蓝墙光照对比](color-bleeding-comparison.png) · [Dust2 新材质光照对比](dust2-materials-comparison.png) · [康奈尔盒阶段对比](cornell-comparison.png) · [Dust2 同机位对比](dust2-comparison.png)', '',
      '| 顺序 | 日期 | 渲染器版本 | 阶段 | 场景 |','| --- | --- | --- | --- | --- |']
for r in records:
    rows.append(f"| {r['index']:02d} | {r['date']} | `{r['commit'][:7]}` | [{r['title']}]({r['image']}) | `{r['scene']}` |")
rows += [
    '', '## 场景与复现', '',
    '- 第 01 张以 4f776dd 重建独立三角形。第 08 张使用与多光源 Dust2 相同的模型、相机和物体变换。',
    '- 第 05、09、10、12 张使用参考图的房间、相机和落地双球。第 05 张使用法线调试着色与黑色背景，第 09–11 张沿用各阶段的灯光类型，重新设置灯位、方向、色温倾向与强度。第 12 张用历史 Lambert 渲染器载入红蓝墙场景。',
    '- 第 14、15 张使用红蓝墙双球场景和 4×4 SSAA。第 16、17 张使用七种 Lambert 材质的 Dust2 街景和 4×4 SSAA。每组共用相机、光源、材质和 sRGB 显示转换。第 14、16 张仅计算直接光，第 15、17 张包含直接光与间接光。',
    '- 第 18 张是康奈尔盒的银色、铜色导体镜面球。第 19 张展示同机位 Dust2 街景中，悬浮在中央高平台前部上空的银色导体镜面球。两张均使用 2×2 SSAA 和每条相机射线 64 条漫反射间接路径。',
    '- 第 20、21 张是折射率 1.52 的玻璃球，与第 18、19 张分别共用机位和灯光。两张均直接截取 1920×1080 渲染区，康奈尔盒使用 4×4 SSAA，Dust2 使用 2×2 SSAA。',
    '- 复现时按清单在 source/main.cpp 设定 ssaa_samples_per_axis、indirect_samples 和 roulette_start_bounce。编译 Release 后传入 1920 1080 和对应的场景文件路径。',
    '- 第 16、17、19、21 张 Dust2 截图使用临时的 Embree 空间索引筛选候选三角形。图元命中判断、BRDF、阴影和俄罗斯轮盘均由本仓库实现。小图与逐三角形求交的渲染结果逐像素核对。',
    '- 历史提交源码以 Release 编译，命令行传入 1920 1080 及场景路径。保留对应版本的 SSAA。第 02 张没有完成计时，等待画面稳定后采集，其余阶段在窗口报告渲染完成后采集。',
    '- windows/ 存放第 01–19 张带标题栏的原始窗口截图，对应的阶段画面仅裁去窗口边框。originals/ 保存此前归档的原尺寸对照资料。',
    '- manifest.json 记录场景、运行命令、渲染尺寸、窗口标题和图像 SHA-256。reproduction/ 保存适配旧版的场景与预览补丁。运行 generate_gallery.py 可从阶段画面重新生成图集与对比图。',
]
(out/'README.md').write_text('\n'.join(rows)+'\n',encoding='utf-8')
print('Gallery created:',out/'index.html')
print('Overview:',out/'overview.png')
