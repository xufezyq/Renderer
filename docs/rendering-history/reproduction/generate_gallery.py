from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import json, html, hashlib

out=Path(__file__).resolve().parents[1]
records=json.loads((out/'manifest.json').read_text(encoding='utf-8'))
regular=r'C:\Windows\Fonts\msyh.ttc'
bold=r'C:\Windows\Fonts\msyhbd.ttc'
def font(size, strong=False): return ImageFont.truetype(bold if strong else regular,size)

W=1644; gap=24; cardw=516; cardh=390; top=156
canvas=Image.new('RGB',(W,top+((len(records)+2)//3)*cardh+32),(16,20,29))
d=ImageDraw.Draw(canvas)
d.text((24,22),'FortuneRenderer · 渲染器演进',font=font(36,True),fill='#f3f6fa')
d.text((24,78),'从三角形与球体，到场景、光源、材质  /  Git 历史版本实际运行截图',font=font(20),fill='#a7b2c4')
d.text((24,112),'2026.09.19 — 2026.11.23   ·   统一 800 × 450   ·   保留各提交原始着色与抗锯齿设置',font=font(16),fill='#8390a4')
for i,r in enumerate(records):
    x=24+(i%3)*(cardw+gap); y=top+(i//3)*cardh
    d.rounded_rectangle((x,y,x+cardw,y+cardh-20),radius=12,fill='#1b2332')
    im=Image.open(out/r['image']).convert('RGB').resize((cardw,290),Image.Resampling.LANCZOS)
    canvas.paste(im,(x,y))
    d.text((x+14,y+300),f"{r['index']:02d}  {r['title']}",font=font(21,True),fill='#f3f6fa')
    d.text((x+14,y+338),f"{r['date']}  ·  {r['commit'][:7]}",font=font(17),fill='#91abc8')
canvas.save(out/'overview.png')

for r in records:
    r['sha256']=hashlib.sha256((out/r['image']).read_bytes()).hexdigest()
(out/'manifest.json').write_text(json.dumps(records,ensure_ascii=False,indent=2),encoding='utf-8')
cards=[]
for i,r in enumerate(records):
    esc=html.escape
    original_link=(f'<p><a href="{r["original_image"]}">查看修复前原图</a> · <a href="{r["patch"]}">查看修复补丁</a></p>' if r.get('preview_modified') else '')
    cards.append(f'''<article><button class="shot" onclick="show({i})" aria-label="放大：{esc(r['title'])}"><img src="{r['image']}" width="800" height="450" alt="{esc(r['title'])}"></button><div class="info"><div class="meta">{r['index']:02d} / {r['date']} / <code>{r['commit'][:7]}</code></div><h2>{esc(r['title'])}</h2><p>{esc(r['description'])}</p><div class="meta">场景：{esc(r['scene'])}</div>{original_link}<details><summary>提交与运行信息</summary><p>{esc(r['message'])}</p><code>{esc(r['window_title'])}</code><p><a href="{r['window_image']}">查看完整窗口截图</a> · <a href="{r['image']}" download>保存原图</a></p></details></div></article>''')
data=json.dumps(records,ensure_ascii=False).replace('</',r'<\/')
page='''<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>FortuneRenderer · 渲染器演进</title><style>
*{box-sizing:border-box}body{margin:0;background:#10141d;color:#f3f6fa;font-family:"Microsoft YaHei",system-ui,sans-serif}main{max-width:1500px;margin:auto;padding:48px 28px}h1{font-size:clamp(28px,4vw,48px);margin:10px 0 18px}header p{color:#a7b2c4;line-height:1.8;max-width:1000px}.label{letter-spacing:3px;color:#90b9e8;font-size:13px}.links{margin:24px 0 32px;display:flex;gap:24px;flex-wrap:wrap}a{color:#9bc8ff}section{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:24px}article{background:#1b2332;border:1px solid #2b3548;border-radius:14px;overflow:hidden}.shot{display:block;width:100%;padding:0;border:0;background:black;cursor:zoom-in}.shot img{display:block;width:100%;height:auto}.info{padding:20px}.meta{font-size:12px;color:#91abc8;overflow-wrap:anywhere}h2{font-size:19px;line-height:1.5;margin:10px 0}p{font-size:14px;line-height:1.8;color:#c4ccda}details{margin-top:16px;font-size:13px}summary{cursor:pointer;color:#a1c9f6}code{font-family:Consolas,monospace}aside{border-left:3px solid #668bb9;padding-left:20px;margin-top:34px;color:#a7b2c4;font-size:14px;line-height:1.9}dialog{background:#10141d;color:white;border:1px solid #465572;border-radius:12px;max-width:96vw;padding:16px}dialog::backdrop{background:#000d}dialog img{display:block;max-width:88vw;max-height:72vh;width:auto;height:auto;margin:auto}dialog .bar{display:flex;gap:16px;align-items:center;justify-content:space-between;margin-bottom:14px}dialog button{background:#253954;color:white;border:1px solid #587494;border-radius:6px;padding:8px 14px;cursor:pointer}#caption{text-align:center;font-size:14px;margin-top:14px}@media(max-width:1050px){section{grid-template-columns:repeat(2,minmax(0,1fr))}}@media(max-width:650px){section{grid-template-columns:1fr}main{padding:28px 16px}}
</style><main><header><div class="label">FORTUNERENDERER / DEVELOPMENT HISTORY</div><h1>从图元到材质，一步一步看见变化。</h1><p>按基础图元到场景、光照、材质的学习顺序，展示 13 张实际运行画面；重建与同视角补充已单独标注。点击图片可放大，用左右方向键切换。</p><p>2026.09.19 — 2026.11.23 · 统一 800 × 450 · 保留原始场景与 SSAA；第 05 张为与后面光源阶段统一布局的几何预览。</p><nav class="links"><a href="overview.png">查看整张演进总览</a><a href="dust2-comparison.png">Dust2 同视角对比</a><a href="README.md">查看截图说明</a><a href="manifest.json">查看提交与截图清单</a></nav></header><section>'''+''.join(cards)+'''</section><aside>历史说明：仓库没有“只有一个三角形”的独立提交。三角形首次出现在 4f776dd，当时与球体、圆盘一同显示，图集按用户要求先展示独立三角形重建预览，再展示球体历史截图。新增 Dust2 法线图与多光源图共用相机及模型。d0a9f3e 是保持同一场景的图元管理重构；构建、文档和清理提交没有独立列图。<br>第 05 张基于 4771f30 渲染器，使用 19edd65 的房间、双球与相机布局，按法线着色并使用黑色背景，作为同场景对比预览；原图在 originals/，补丁和场景在 reproduction/。第 01 张是独立三角形重建；第 08 张使用原法线渲染器并统一为多光源 Dust2 的相机与模型。其余截图来自各提交原始渲染源码与 XML。构建使用独立 CMake 入口及各阶段完全相同的仓库 MiniFB / GLM 依赖，第 05 张为统一布局的重建预览；第 01 张为独立三角形重建、第 08 张仅统一 Dust2 场景视角；其余阶段未修改渲染源码或场景。原始窗口截图保存在 windows/；展示图仅裁去窗口边框。画面亮度差异保留原样，光照阶段显示辐照度，材质阶段显示含 Lambert BRDF 的出射辐射亮度，无法仅凭亮度判断质量。窗口内计时为本机此次运行结果。</aside></main><dialog id="viewer"><div class="bar"><button onclick="move(-1)">← 上一张</button><button onclick="viewer.close()">关闭 Esc</button><button onclick="move(1)">下一张 →</button></div><img id="large" alt=""><div id="caption"></div></dialog><script>
const records='''+data+''';let current=0;const viewer=document.getElementById('viewer');function show(i){current=(i+records.length)%records.length;const r=records[current];document.getElementById('large').src=r.image;document.getElementById('large').alt=r.title;document.getElementById('caption').textContent=`${r.index.toString().padStart(2,'0')} / ${records.length} · ${r.title} · ${r.date} · ${r.commit.slice(0,7)}`;if(!viewer.open)viewer.showModal()}function move(n){show(current+n)}document.addEventListener('keydown',e=>{if(!viewer.open)return;if(e.key==='ArrowLeft')move(-1);if(e.key==='ArrowRight')move(1)});viewer.addEventListener('click',e=>{if(e.target===viewer)viewer.close()});</script></html>'''
(out/'index.html').write_text(page,encoding='utf-8')
rows=['# FortuneRenderer 阶段成果截图','','13 张截图按学习顺序排列：单独三角形 → 单独球体 → 多图元 → 场景 → 光照 → 材质；画面分辨率均为 800×450。打开 index.html 可放大并用方向键切换；overview.png 是演进总览。','','| 顺序 | 日期 | 提交 | 阶段 | 场景 |','| --- | --- | --- | --- | --- |']
for r in records:
    rows.append(f"| {r['index']:02d} | {r['date']} | `{r['commit'][:7]}` | [{r['title']}]({r['image']}) | `{r['scene']}` |")
rows += ['','## 新增图片','','第 01 张是独立三角形教学重建；第 08 张是 Dust2 同视角法线着色。Dust2 的相机参数、全部模型顶点及物体变换与多光源版已核对一致。对比图：dust2-comparison.png。','','## 康奈尔盒修复','','原历史版本对所有三角形使用相同的固定颜色，导致墙体、地板与箱体连成大块纯色。第 05 张采用后面光源阶段 19edd65 的房间、两个球体和相机布局，移除光源，以法线颜色及黑色背景展示几何阶段；这不是原提交未经修改的输出，已在标题和清单中标注。原图：[查看修复前](originals/04_4771f30_cornell_box.png)，补丁：[查看着色修复](reproduction/4771f30-matched-preview.patch)。','','## 历史与复现说明','','- 没有单独三角形的历史提交；它首次出现在 4f776dd，与球体、圆盘一起显示。本图集按用户要求从独立三角形重建预览开始，再展示球体历史截图。','- d0a9f3e 保持相同图元场景并重构管理方式；构建、文档和清理提交未单独列图。','- 所有截图基于各提交 source/ 和 XML。第 05 张按用户要求统一为后面光源阶段的房间、双球及相机布局，并采用法线调试着色与黑色背景；保留 4771f30 的 SSAA。它是重建预览，非原提交未经修改的截图；第 01 张为独立三角形重建，第 08 张统一为多光源 Dust2 的模型与相机；其他阶段未改动。','- 在主仓库 build/history-capture/ 中解出历史文件，以独立 CMake 项目编译 Release。MiniFB 与 GLM 在这些提交间没有变化，故共用仓库依赖。此方法避开历史工程中缺失的测试文件。第 05 张着色修正补丁保存在 reproduction/4771f30-matched-preview.patch。','- 各版本通过原有命令行传入 800 450 及相应场景路径，保留各提交原有 SSAA 设置。早期球体原默认 800×600，为便于比较改用其原生支持的 800×450 参数。','- 等标题显示 Render time 后截图；无完成计时的早期球体版本等待 4 秒再截图，并人工检查完成画面。','- windows/ 保存带边框与标题的原始窗口截图。目录中的阶段 PNG 仅裁去窗口边框，未调整颜色、曝光或渲染内容。overview.png 对这些图片等比例缩小并添加文字。','- 光源阶段为辐照度显示；最新材质阶段乘 Lambert BRDF，亮度变化是实际渲染结果，未人为补亮。当前没有纹理及间接光。','- manifest.json 包含完整提交号、场景路径、实际运行命令、窗口标题和阶段 PNG SHA-256。','- 未切换分支，也未修改当前 source/、scenes/。图集永久保存于 docs/rendering-history/；历史预览源码及编译结果位于已忽略的 build/ 下。','','## 文件','','- index.html：离线可用的逐张图集。','- overview.png：整张演进总览。','- 01_…png 至 13_…png：阶段画面。','- windows/：原始窗口截图。','- manifest.json：可核对的截图清单。']
(out/'README.md').write_text('\n'.join(rows)+'\n',encoding='utf-8')
print('Gallery created:',out/'index.html')
print('Overview:',out/'overview.png')
