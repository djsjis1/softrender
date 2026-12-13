# 变更日志

> 只记用户可感知的功能、修复、兼容性与弃用。逐轮流水在 [archive/](archive/)；当前数字与验证快照以 [project_context.md](project_context.md) 为准。

## 未发布

- 工程：移除 `include/softrenderer/` 前缀层，模块目录直接位于 `include/` 下（下游写法改为 `#include <core/framebuffer.h>`，**破坏性变更**，见 [ADR-009](adr/ADR-009-drop-include-prefix.md)）；io 的实现、私有头与公共声明合并到同一目录 `include/io/`（`src/` 整体删除，私有头收进 `io/detail/`，见 [ADR-008](adr/ADR-008-io-single-tree-layout.md)）；版本头改为 `generated/version.h`；补回 `output/.gitkeep`（新克隆后示例不再静默不出图）；`.gitignore` 补齐密钥类忽略；新增代理入口 `AGENTS.md`。
- 修复：2D 图元对非有限参数的漏网路径——粗线端点含 NaN 时会在有限那一端画出圆帽，多边形任一顶点含 NaN 时剩余两顶点之间的边仍会画出残段（`render/draw2d/shape2d.h`）。
- 文档：guide 重编号为 `00`–`32`、engineering 为 `01`–`16`，合并 5 组同主题篇目（裁剪、抗锯齿、后处理、构建、性能测量）；`docs/README.md` 改为按任务导航；本文件改为版本级摘要，逐轮流水移入 `archive/`。
- 修正文档中的过时口径：`find_package` 版本号、安装闭包不含第三方解析器头、后处理算子的命名空间与 include 路径、示例编号。

## 2.0.0 — 分层与组件化

- 公共头唯一入口 `include/`，全部符号在 `sr`；按组件导出 `SoftRenderer::core / render / scene / io / runtime`（可选 `entt`）与聚合目标 `softrenderer`。见 [ADR-001](adr/ADR-001-namespace-convergence.md)、[ADR-004](adr/ADR-004-module-boundaries.md)。
- 多存储像素格式：`BasicFramebuffer<PixelT>`，RGBA8888 / RGB565 / Gray8 可直接作为渲染目标。见 [ADR-005](adr/ADR-005-pixel-formats.md)。
- 裸机契约：core / math / render / resource / scene 公共头零 `throw`、零 RTTI，`-DSR_NO_EXCEPTIONS=ON` 自动裁剪宿主组件。见 [ADR-007](adr/ADR-007-baremetal-freestanding.md)。
- 光栅覆盖统一为整数子像素（[ADR-003](adr/ADR-003-raster-coverage.md)）；数据与任务错误统一为状态 + 错误文本（[ADR-002](adr/ADR-002-data-and-task-errors.md)）；`rasterizer_fast` 定位为实验路径、不接入主链路（[ADR-006](adr/ADR-006-rasterizer-fast-positioning.md)）。
- 渲染能力：`ForwardPipeline` 门面（阴影贴图 + 队列排序 + FXAA）、2D 子系统 `sr::draw2d`、glTF / 骨骼动画 / IBL / 粒子、半分辨率 Bloom 与分条并行后处理。
- 工程设施：压测探针 `renderer_stress`、固定场景基线 `renderer_benchmark`、Chrome Tracing Profiler、CI 门禁（三平台构建测试、sanitizers、TSAN、baremetal、覆盖率棘轮）。
- **兼容性**：1.x 的 `src/` 头路径与全局命名空间不再提供，也没有旧头转发。迁移时把 `#include` 改为 `<...>` 并给类型加 `sr::` 前缀；CMake 用 `find_package(SoftRenderer 2.0 CONFIG REQUIRED)`。
