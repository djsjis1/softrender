# SoftRenderer 文档

> 入口在这里。找文档先看「按任务找文档」；学原理顺着 `guide/` 读；改工程看 `engineering/`；查"现在到底什么状态"看 `project_context.md`。

## 按任务找文档

| 我想… | 看哪里 |
| --- | --- |
| 从零学渲染 | [00 导读](guide/00-导读.md) 的 14 阶段路线 → `guide/` 顺着读 |
| 理解某个模块、找某个头文件 | [modules.md](modules.md) → `include/softrenderer/` 对应目录 → `guide/` 对应篇 |
| 看分层与依赖红线 | [architecture.md](architecture.md) |
| 构建、测试、集成、安装 | [03 构建集成与安装导出](engineering/03-构建集成与安装导出.md) |
| 知道什么东西放在哪 | [04 项目文件结构](engineering/04-项目文件结构.md) |
| 写或跑测试、像素回归 | [01 单元测试与工程质量](engineering/01-单元测试与工程质量.md)、[02 像素级回归测试](engineering/02-像素级回归测试.md) |
| 改 CI | [06 CI/CD 配置](engineering/06-CI-CD配置.md) |
| 加或升第三方库 | [07 第三方库总览](engineering/07-第三方库总览.md)、`third/README.md` |
| 图像或模型加载 | [08 图像加载](engineering/08-通用图像加载器与stb_image集成.md)、[09 glTF 加载](engineering/09-glTF加载与PBR材质.md) |
| 用 Arena / 命令缓冲 / ECS / 日志 | [10](engineering/10-内存池分配器.md) / [11](engineering/11-命令缓冲与线程池.md) / [12](engineering/12-ECS场景管理.md) / [13](engineering/13-日志系统-spdlog集成.md) |
| 测性能、找热点 | [14 性能测量](engineering/14-性能测量-基准压测与Profiler.md) → [15 性能优化指南](engineering/15-性能优化指南.md) |
| 跑在裸机上 | [16 裸机集成](engineering/16-裸机与无操作系统集成指南.md) |
| 知道为什么这么设计 | `adr/`（[索引](adr/README.md)） |
| 排查问题 | [troubleshooting.md](troubleshooting.md) |
| 当前状态、待办、变更 | [project_context.md](project_context.md) / [tasks.md](tasks.md) / [changelog.md](changelog.md) |

## 目录结构

| 路径 | 内容 | 编号 |
| --- | --- | --- |
| [guide/](guide/) | 教学主线：数学 → 渲染管线 → 进阶效果，一条连续学习路径 | `00`–`32` |
| [engineering/](engineering/) | 工程实践：构建、测试、第三方库、模块用法、性能、集成 | `01`–`16` |
| [adr/](adr/README.md) | 架构决策记录：为什么这样设计、放弃了什么 | `ADR-001`–`007` |
| [archive/](archive/) | 历史快照（逐轮变更日志），只读 | — |
| 顶层 | 架构、模块、现状、任务、排错、变更摘要 | — |

## 顶层文档

| 文件 | 内容 |
| --- | --- |
| [architecture.md](architecture.md) | 分层、数据流、不变量与红线 |
| [modules.md](modules.md) | 每个模块的职责、依赖与扩展点 |
| [project_context.md](project_context.md) | 当前状态、验证快照、常用命令 |
| [tasks.md](tasks.md) | 进行中任务与遗留项 |
| [troubleshooting.md](troubleshooting.md) | 已踩过的坑与排查步骤 |
| [changelog.md](changelog.md) | 版本级变更摘要；逐轮流水在 `archive/` |

## 数字只认这三处

用例数、场景数、性能数据在多个文档里出现过，冲突时按此顺序取：

1. [project_context.md](project_context.md) — 当前验证快照（含工具链与未完成项）
2. [tasks.md](tasks.md) — 当前进度与遗留任务
3. [archive/](archive/) — 逐轮变更与当时的实测数字

其余文档提到具体数字时，以上三处为准；教程正文不重复保存计数。

## guide 章节

| 段 | 篇目 | 内容 |
| --- | --- | --- |
| 数学 | `00`–`13` | 导读、向量、点积、叉积、矩阵、齐次坐标、变换、投影、视口、四元数、插值、反射折射、速查表 |
| 管线 | `14`–`23` | 管线全景、光栅化、三维变换、深度测试、纹理映射、光照、裁剪（近平面到完整视锥）、阴影、Mipmap、抗锯齿（MSAA 与 FXAA） |
| 进阶 | `24`–`32` | PBR、后处理（Bloom/SSAO/全屏效果）、多线程光栅、透明渲染、增量边函数与 SIMD、延迟渲染、IBL、骨骼动画、粒子 |

## engineering 章节

| 编号 | 主题 |
| --- | --- |
| `01`–`02` | 单元测试与工程质量、像素级回归测试 |
| `03`–`06` | 构建集成与安装导出、项目文件结构、代码规范、CI/CD |
| `07`–`09` | 第三方库、图像读写、glTF 加载与 PBR 材质 |
| `10`–`13` | 内存池、命令缓冲与线程池、ECS、日志 |
| `14`–`15` | 性能测量（基准 / 压测 / Profiler）、性能优化指南 |
| `16` | 裸机与无操作系统集成 |

## 维护约定

- 一篇文档只讲一个主题；同主题已有篇目时在原篇扩展，不新建副本。
- 编号连续，新增篇目追加在所属目录末尾，不留空号；删除或合并篇目后同步修三类引用——链接路径、链接标签里的编号、正文提到的文件名。
- 文末不再维护"上一篇/下一篇"线性导航，统一从本页进入。
- 逐轮流水写入 `archive/`，`changelog.md` 只保留版本级摘要。
