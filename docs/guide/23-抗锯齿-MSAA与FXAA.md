# 23 · 抗锯齿：MSAA 与 FXAA

> 斜线边缘的"楼梯"是离散采样的原罪。本篇讲清锯齿的成因，以及渲染器用来消除它的两种手段：几何侧的 **MSAA** 与后处理侧的 **FXAA**。

## 一、锯齿从哪来

光栅化对每个像素做二值判定：中心点在三角形内 → 画，否则 → 不画。当三角形边缘斜穿像素时，相邻像素要么全亮要么全暗，形成阶梯——这就是**走样（aliasing）**。根本原因是采样率（1 样本/像素）低于信号频率（边缘的高频跳变）；提高采样率或低通滤波可以消除它。

## 二、MSAA：多子样本覆盖，着色只跑一次

**每个像素取 N 个子采样点**（如 4 个），各自独立做"在不在三角形内"的覆盖判定和深度测试，但**片元着色只跑一次**（用像素中心的重心坐标），结果颜色只写入被覆盖且通过深度测试的样本槽；最后 **resolve**（合成）时把 N 个样本取平均。边缘像素只有部分样本被覆盖（如 4 个中 2 个），resolve 后得到"半透明"的混合色——视觉上就是平滑过渡。

与 **SSAA**（超采样）的区别：SSAA 对每个子样本都跑完整片元着色器（N 倍开销）；MSAA 只多做 N 次廉价的覆盖 + 深度测试，这是 GPU 硬件的标配方案。

4x MSAA 常用**旋转网格**采样（避免与水平/垂直边缘对齐导致漏采）：`(+3/8, +1/8), (+1/8, +3/8), (-1/8, -3/8), (-3/8, -1/8)`，即 `core/msaa_framebuffer.h` 的 `kMSAA4Offsets`。

### 实现边界与提交顺序

`stage11_msaa` 使用 `sr::MSAAFlatRenderer`：输入已是屏幕坐标与常量颜色，不走通用 Shader。共享 `coverage.h` 判定样本后，立即在同一深度通过分支提交该样本颜色，没有额外的像素中心深度竞争；即使中心在三角形外，被覆盖的子样本仍然着色，背景也不能覆盖已被近处几何占据的样本颜色。`MSAAFramebuffer` 的尺寸必须为正，容量溢出抛出 `length_error`；非法样本编号不读写，非法像素的 `coverageCount` 返回 0。单独使用 `testDepth`/`setSample` 时，调用方仍需保证颜色仅在深度通过后提交；`resolve` 平均所有样本，包括未覆盖的背景色。

## 三、FXAA：在最终图像上找边缘再模糊

MSAA 需要多样本缓冲，且对纹理边缘、透明物体无能为力。FXAA（Fast Approximate Anti-Aliasing）是纯后处理方案——在最终 8 位图像上检测亮度边缘，沿边缘方向模糊。不需要几何信息，开销极低，但边缘略模糊。

| | MSAA | FXAA |
|---|---|---|
| 需要什么 | 多样本深度 + 颜色缓冲 | 最终 8 位 LDR 图像 |
| 开销 | 中-高（N 倍覆盖 + 深度测试） | 极低（1 pass 全屏） |
| 纹理/透明物体边缘 | 不处理 | 能处理 |
| 边缘精度 | 精确 | 近似，可能略模糊 |
| 适用 | 前向渲染的几何边缘 | 任何输入图像 |

算法步骤：

1. **3×3 邻域亮度**：感知亮度 `lum = 0.299R + 0.587G + 0.114B`
2. **对比度判断**：`max - min < threshold` 则跳过（平坦区不需要 AA）
3. **边缘方向**：比较水平/垂直梯度，更大者为主方向
4. **沿边搜索**：沿边缘方向向两端搜索，找亮度回到 min/max 的端点
5. **亚像素偏移**：根据搜索距离计算 `pixelOffset`，在最陡一侧偏移采样

## 四、对应代码

| 概念 | 代码 |
|---|---|
| 多样本帧缓冲 | `core/msaa_framebuffer.h`：`MSAAFramebuffer<N>`、`testDepth(x, y, sampleIdx, z)`、`resolve(dst)` |
| 常量颜色采样管线 | `render/pipeline/msaa_renderer.h`：`sr::MSAAFlatRenderer<1/4>` |
| MSAA 示例 | `examples/stage11_msaa.cpp` |
| FXAA | `render/postprocess/post_processing.h`：`sr::postprocess::fxaa(src, dst)` |
| FXAA 参数 | 同文件常量 `FXAA_EDGE_THRESHOLD`（1/8）、`FXAA_EDGE_THRESHOLD_MIN`（1/128）、`FXAA_SEARCH_STEPS`（8） |

```cpp
#include <softrenderer/render/postprocess/post_processing.h>

Framebuffer aaResult(W, H);
sr::postprocess::fxaa(srcFramebuffer, aaResult);
```

## 五、动手实验

1. 对比 `sr::MSAAFlatRenderer<1>` 与 `<4>`；8/16 样本需要先定义对应采样模式，不能只改模板参数。
2. 把采样偏移全改成 `{0,0}`（4 个样本都在中心），MSAA 退化成无 AA——理解"采样点分布"的重要性。
3. 对 `stage10_shadow` 输出跑一遍 FXAA，对比斜线和球体边缘。
4. 把 `FXAA_SEARCH_STEPS` 从 8 改到 2——长边缘处理不完整，出现残余锯齿；把 `FXAA_EDGE_THRESHOLD` 改大——更多平坦区被误判为边缘而模糊。

## 六、小结

- 锯齿 = 采样率不足。
- **MSAA**：多子样本做覆盖 + 深度，着色只 1 次；旋转网格避免轴向偏差；resolve 取平均产生边缘半透明混合。
- **FXAA**：纯后处理，按亮度找边、沿边模糊；极低成本，顺带处理纹理与透明边缘，代价是边缘略模糊。

---
