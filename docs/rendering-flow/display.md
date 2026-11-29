# 工作线程与窗口显示

[返回渲染总览](README.md)

```mermaid
flowchart TD
    Run["Renderer::run 打开窗口并启动工作线程"]
    Run --> Work["工作线程通过 m_nextPixel 原子领取像素索引"]
    Work --> Calc["RednerPixel 计算线性 RGB"]
    Calc --> Publish["持锁写入已转为 sRGB 的 m_renderBuffer 像素，登记完成索引"]
    Publish -->|领取下一像素| Work
    Run --> Poll["主线程持锁取走已完成索引"]
    Publish -.->|已完成的像素| Poll
    Poll --> Copy["按索引复制到 m_displayBuffer"]
    Copy --> Present["mfb_update_ex 更新窗口"]
    Present -->|全部像素首次显示| Title["FormatRenderTime 生成耗时标题"]
    Present -->|窗口继续刷新| Poll
    Title -->|窗口继续刷新| Poll
    Present -->|窗口退出| Stop["设置停止标志，等待工作线程结束，关闭窗口"]
```

每个有效像素索引由一个工作线程领取。像素内先在线性空间平均，`PackColor` 再把各通道限制在 0 到 1，执行 sRGB 编码并量化为 8 位。主线程每次只复制新完成的像素，再把整个显示缓冲提交给 MiniFB；所有像素显示完成后，窗口继续响应事件。[renderWorker、PackColor 与 run](../../source/Renderer.cpp) · [耗时格式化](../../source/RenderTiming.cpp)
