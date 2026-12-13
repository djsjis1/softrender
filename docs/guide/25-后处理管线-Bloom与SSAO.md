# 25 · 后处理管线：HDR、Bloom、SSAO 与全屏效果

> PBR + 强光产生远超 1.0 的 HDR 值，8 位屏幕显示不了。后处理在"渲染完之后、显示之前"对整张图做全屏操作：色调映射把 HDR 压回 LDR，Bloom 让亮区产生光晕，SSAO 给缝隙加上接触暗影，DOF/暗角/色差做镜头模拟。全部算子位于 `include/softrenderer/render/postprocess/post_processing.h` 的 `namespace sr::postprocess`。

## 一、为什么需要浮点帧缓冲

8 位 `Framebuffer` 每通道 [0,255]，对应 [0,1]。但 PBR 高光、自发光、太阳直射可以轻易到 10、100。直接 clamp 到 1 会丢失所有亮度层次——一片死白。解法：渲染到**浮点帧缓冲** `sr::FloatFramebuffer`（每像素 `Vec3f`）暂存 HDR 值，最后一步再压回 [0,1]（`resolveToLdr`）。

## 二、色调映射（Tone Mapping）

把 [0,∞) 映射到 [0,1] 的非线性曲线。最简的是 Reinhard `c/(c+1)`，但高光会发灰。本项目用 **ACES 近似**（`acesToneMap`）：

$$\text{ACES}(x) = \frac{x(2.51x+0.03)}{x(2.43x+0.59)+0.14}$$

它有漂亮的**肩部滚降**：亮区逐渐饱和而非硬截断，暗区保持对比度。色调映射后还需 **gamma 校正**（线性→sRGB，`pow(c, 1/2.2)`，`gammaCorrect` / 数值等价的快速版 `gammaCorrectFast`），否则画面偏暗。

## 三、Bloom（辉光）

模拟镜头/眼睛对亮区的散射：亮物体周围出现柔和光晕。三个 building block：

1. **亮部提取** `brightPass(src, dst, threshold)`：只保留亮度 > 阈值的像素，其余置黑。
2. **高斯模糊** `gaussianBlur(src, dst, horizontal, radius)`：可分离两遍模糊（水平 + 垂直）。
3. **加法合成** `addBlend(dst, bloom, intensity)`：原图 + 模糊图 × 强度。

> 为什么可分离？2D 高斯核 = 1D 水平 × 1D 垂直，两遍 1D 卷积等价于一遍 2D，但开销从 O(r²) 降到 O(2r)。

一步到位的入口是 `bloom(src, dst, BloomParams{threshold, intensity, blurRadius})`：`blurRadius` 按全分辨率口径配置，内部在**半分辨率**缓冲上做模糊再合成（`BloomScratch` 保存中间缓冲），成本约为全分辨率的 1/4。所有带 `Rows` 后缀的函数（`brightPassRows` / `gaussianBlurRows` / `bloomPrepareRows` …）都接受 `[yBegin, yEnd)` 行区间，供线程池分条并行调用。

## 四、SSAO 屏幕空间环境光遮蔽

经典环境光是一个常数——背对光源的死角也收到同样亮度，画面失去立体感；真正的全局光照计算量巨大。**SSAO** 是折中：只用深度 + 法线缓冲，在屏幕空间估算每个像素被周围几何遮挡的程度。

对每个像素，在视图空间法线半球内撒 N 个随机采样点：投影回屏幕空间查深度；若采样点深度 > 该处实际深度，说明被更近的物体遮挡；被遮挡的采样点比例 = AO 因子（0 = 全遮挡暗，1 = 全亮）。

| 组件 | 做什么 |
|---|---|
| `SSAOConfig::sampleCount`（默认 16） | 半球内随机采样方向数 |
| `radius`（默认 0.5，视图空间）/ `bias`（默认 0.025） | 遮蔽搜索范围；偏移防自遮挡 |
| `noiseSize`（默认 4） | 噪声纹理旋转向量，每像素旋转采样核，16 个样本转出几百个方向 |
| Range Check | 只计距离在半径内的遮挡，避免远处物体误判 |
| `SSAO::blur(aoIn, W, H, aoOut, radius)` | 降噪后再合成 |

```cpp
#include <softrenderer/render/postprocess/post_processing.h>

sr::postprocess::SSAO ssao;
ssao.configure({/*sampleCount=*/16, /*radius=*/0.5f, /*bias=*/0.025f, /*noiseSize=*/4});
ssao.compute(viewPos, viewNormal, depth, W, H, viewProj, aoMap);
sr::postprocess::SSAO::blur(aoMap, W, H, smoothAo, 2);
// 合成：ambient *= ao，在片元着色器中
```

局限：**屏幕空间**看不到被遮挡的几何（如物体背后的墙），可能产生错误 AO；低分辨率噪声需要降噪；每像素 16–64 次随机采样 + 投影 + 深度比较，是最贵的后处理算子之一。

## 五、更多全屏效果

| 效果 | 函数 | 原理 |
|---|---|---|
| DOF 景深 | `depthOfField(color, depth, W, H, focusDist, focusRange, maxBlur, …)` | 根据深度计算 CoC，按半径分桶模糊 |
| 径向运动模糊 | `radialMotionBlur` | 沿屏幕径向方向采样 |
| 暗角 | `vignette(fb, strength)` | 边缘亮度衰减 |
| 色差 | `chromaticAberration(src, W, H, offset, out)` | R/B 通道径向偏移 |

DOF 的核心是 **CoC = \|depth − focusDist\| / focusRange**：CoC 越大模糊半径越大，焦点平面完全清晰。每像素半径由自身 CoC 决定，因此不能拆成"先横后纵"两趟（两趟与二维窗口不等价）。

## 六、综合示例：群星闪耀

`examples/demo_stars.cpp` 用上述管线纯 CPU 生成 1920×1080 星空图：

| 层 | 技术 | 说明 |
|---|---|---|
| 星云背景 | FBM 分形噪声 | 紫蓝 + 橙红双色，5 层 octave |
| 暗星 ×800 | 高斯衰减点 | 不同色温（蓝/白/橙），半径 0.3~0.9px |
| 亮星 ×80 | 高斯 + 外层光晕 | HDR 强度 1~4，半径 1~2.5px |
| 超亮星 ×12 | 多层高斯 + 十字衍射 | HDR 强度 5~15，衍射光芒 30~90px |
| 色调映射 / Gamma | ACES 近似 / sRGB 2.2 | HDR→LDR，亮星不过曝 |

关键技术点：所有星星用加法混合累积到 `sr::FloatFramebuffer`（亮度可超 1.0）；高斯衰减 `exp(-dist²/(2σ²))` 模拟点扩散函数；十字衍射为 4 条线，立方衰减且宽度随距离缩小；色温映射把随机温度转成蓝白/白/橙红 RGB。207 万像素、星云逐像素 FBM 约 2 秒，星星绘制约 0.5 秒，色调映射约 0.3 秒，单线程 Release 总计约 3 秒。

## 七、动手实验

1. 把 Bloom 的 `blurRadius` 从 12 改到 30，光晕变大变柔。
2. 把 ACES 换成 Reinhard，对比高光区的"白度"和色彩饱和度。
3. 去掉 gamma 校正，画面明显偏暗——显示器需要 sRGB 编码。
4. 把 SSAO 的 `sampleCount` 从 16 改到 4——噪点暴增但快很多；`radius` 翻倍——接触阴影变宽；去掉 blur——出现明显黑白噪点。
5. 把 DOF 的 `maxBlur` 调到 30，观察边缘采样成本的增长。

## 八、小结

- HDR 浮点缓冲暂存超 1 的亮度；**色调映射**（ACES）+ gamma 压回 LDR。
- **Bloom** = 亮部提取 + 可分离高斯模糊 + 加法合成；`bloom()` 入口在半分辨率上完成。
- **SSAO** 从深度 + 法线重建遮挡，必须配 Range Check 与降噪。
- 后处理是"全屏 pass"，实时预览中应优先降分辨率，而不是逐算子微优化。

---
