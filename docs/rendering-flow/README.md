# FortuneRenderer 渲染流程图

从 `main()` 到 MiniFB 窗口，一次像素采样会经过相机、场景求交和光照积分。图中箭头按程序追踪射线的方向阅读。着色时，光的贡献沿路径返回到相机。

```mermaid
flowchart TD
    Start["main 读取分辨率和场景路径"] --> Load["Renderer 构造时加载 XML 场景"]
    Load --> Camera["按场景相机和视口尺寸初始化 Camera"]
    Camera --> Run["Renderer::run 打开 MiniFB 窗口并启动工作线程"]
    Run --> Pixel["工作线程领取像素，生成一个或多个子像素样本"]
    Pixel --> Ray["Camera::GetRay 生成世界空间射线"]
    Ray --> Hit{"Scene::Intersect 找到最近命中点？"}
    Hit -->|否| Black["样本返回黑色"]
    Hit -->|是| Mirror{"理想镜面？"}
    Mirror -->|是| Reflect["按菲涅尔反射率更新权重，追踪反射射线"]
    Reflect --> Hit
    Mirror -->|否| Shade["按路径权重累加直接光照和可选的间接光照"]
    Black --> Avg["在像素内平均线性 RGB"]
    Shade --> Avg
    Avg --> Pack["工作线程转换为 sRGB，提交像素及索引"]
    Pack --> Display["主线程刷新 MiniFB 窗口，直至退出"]
```

| 从哪里看 | 图中要回答的问题 |
| --- | --- |
| [场景加载](scene.md) | 材质在何时建立？光源、物体和图元怎样从 XML 进入场景？ |
| [相机采样与求交](rays.md) | 一个像素发出几条射线？局部空间的图元命中怎样变成世界空间的最近交点？ |
| [BRDF 与路径反弹](brdf.md) | 同一个材质函数在哪里影响直接光照，在哪里改变间接路径的权重？ |
| [光源与阴影](lighting.md) | 一盏灯的亮度、入射角和遮挡怎样决定它对命中点的贡献？ |
| [线程与显示](display.md) | 谁负责计算像素，谁负责把已完成的像素显示出来？ |

入口和调度可对照 [main.cpp](../../source/main.cpp) 和 [Renderer.cpp](../../source/Renderer.cpp)。各模块页直接链接实现文件，函数名可用于在源码中定位。

## 更新方式

每张图的源文件就是所在的 Markdown 页面。修改模块行为时，一起修改对应的 Mermaid 节点、分支和公式。只有跨模块调用或数据流变化时才需要同步改总览。新增模块图时，在上表添加入口，在模块页链接实现，并用支持 Mermaid 的 Markdown 预览检查图形。
