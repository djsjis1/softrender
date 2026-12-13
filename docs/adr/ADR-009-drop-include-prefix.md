# ADR-009：移除 `include/softrenderer/` 前缀层

- 状态：已采纳
- 日期：2026-12-14
- 替代/被替代：**部分替代** [ADR-004](ADR-004-module-boundaries.md) 与 [ADR-008](ADR-008-io-single-tree-layout.md)（仅「公共头前缀层」部分）
- 决策版本：2026-12-14
- 采纳依据：本人决策 2026-12-14（用户明确指令：不要再为库名单开一层文件夹）

## 背景与问题

ADR-004 把公共头集中到 `include/softrenderer/`，把库名当作 include 前缀，用来避开与第三方同名的风险。
代价是每个头多一层：`include/softrenderer/core/framebuffer.h`，下游写 `#include <softrenderer/core/framebuffer.h>`。
本项目无外部使用者（ADR-004 已记录），这一层只服务「将来可能对外发布」的假设，日常阅读与输入都要多打一段。

问题：去掉前缀层，是否值得用「通用目录名直接进入 include 根」来换？

## 约束与决策标准

1. 模块目录与构建组件保持一一对应（`core/` `math/` `render/` … 各是一个组件）；
2. 私有头（`io/detail/`）与第三方头仍不得进入安装产物，且判据必须可机械验证；
3. 安装后仍落在独立的安装前缀 `<prefix>/include/` 下，不写系统全局 include。

## 备选方案

### 方案 A：保留 `include/softrenderer/` 前缀

- 优点：不占用使用者的 include 根，几时对外发布都不易与他人撞名。
- 缺点：多一层目录；路径与 `#include` 都更长；对单人教学项目收益停留在假设层面。

### 方案 B：去掉前缀层，模块目录直接位于 `include/` 下（选中）

- 优点：目录树与组件表一一对应，路径短一层，`#include <core/framebuffer.h>` 与文件系统所见一致。
- 缺点：`core` / `math` / `render` / `io` / `resource` / `runtime` / `scene` 以及生成的 `version.h`
  会占据使用者的 include 根；若将来与他人库装进同一全局 include 目录，撞名风险由使用者承担。

### 方案 C：换成短前缀 `sr/`

- 优点：兼顾短路径与命名隔离。
- 缺点：仍然是一层，没有解决「多一层」这个原始诉求，只是换了个名字。

## 决策与理由

采用 **方案 B**。前缀层的唯一价值是命名隔离，而该风险只在「装进系统全局 include 或与他人库共用前缀」时兑现；
本项目安装到独立前缀（`<prefix>/include/`），且无外部使用者，用一层目录去防一个当前不存在的风险不划算。
私有头的边界不依赖前缀层，继续由 ADR-008 的 `detail/` 规则守住（安装过滤、逐头编译过滤、include 白名单禁止项、下游安装断言）。

风险与缓解：在下游 README/04 号文档中明确「模块目录直接占 include 根」，需要与他人库共用前缀时改用独立安装前缀或 `add_subdirectory`。

## 后果与实施影响

- 源码：7 个模块目录从 `include/softrenderer/` 上移到 `include/`；`include/softrenderer/` 目录消失。
- 头文件路径与 `#include`：全库 96 处 `#include <softrenderer/...>` 改写为 `<模块/...>`；使用者的写法随之变化，属**破坏性变更**。
- 版本头：生成路径 `generated/softrenderer/version.h` → `generated/version.h`，安装到 `${CMAKE_INSTALL_INCLUDEDIR}` 根；
  EnTT 适配头安装到 `include/entt/`；`sr_entt` 的 `INSTALL_INTERFACE` 同步去掉 `/softrenderer`。
- 门禁：`check_boundaries.cmake` 的扫描根改为 `SR_INCLUDE_DIR` 本身；`check_doc_paths.cmake` 的解析基址改为 `include/`；
  `public_headers_check` 的过滤规则改为 `^io/detail/`。顺带修正了循环依赖检查此前从未生效的取值缺陷（旧正则抓的是整行而非头路径）。
- 版本策略：本次不升版本号。理由：无外部使用者、2.0.0 尚未对外发布；若已存在外部引用，应按破坏性变更升 3.0.0。
- 回滚：把 7 个目录移回 `include/softrenderer/` 并把上述配置改回，单个提交可整体 revert。
- 验证：`cmake -DSR_INCLUDE_DIR=... -P check_boundaries.cmake`、`cmake -DSR_SOURCE_DIR=... -P check_doc_paths.cmake`、
  全库 md 链接检查；配置与编译需另行执行。
