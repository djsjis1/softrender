# ADR-008：io 的实现与公共头合并为单树布局

- 状态：已采纳
- 日期：2026-12-14
- 替代/被替代：**部分替代** [ADR-004](ADR-004-module-boundaries.md)（仅目录布局部分；组件化、分层方向、安装边界与命名空间决策继续有效）
- 决策版本：2026-12-14
- 采纳依据：本人决策 2026-12-14（用户明确指令：把 `src/softrenderer/io` 与 `include/softrenderer/io` 合并成一个文件夹）

> **前缀层部分已被 [ADR-009](ADR-009-drop-include-prefix.md) 取代（2026-12-14）**：本文中的 `include/softrenderer/io/`
> 现为 `include/io/`；单树布局与 `detail/` 私有头规则本身不变。

## 背景与问题

ADR-004 选择了「公共 `include/` + 私有 `src/`」。落地后 `src/` 只剩一个子目录：
`src/softrenderer/io/` 的 12 个文件，与 `include/softrenderer/io/` 五个公共声明几乎同名同路径。
后果是读者要在两棵名字只差一层前缀的树之间来回跳，新增 io 文件时还要先判断「该放哪棵树」；
顶层为一个 12 文件的目录保留 `src/`，却在文档里反复解释「这里不是公共 API」。

问题：能否去掉 `src/` 顶层目录，同时不削弱「公共接口 vs 私有实现」这条必须可机械验证的边界？

## 约束与决策标准

1. `include/` 必须是下游 `#include <softrenderer/...>` 的唯一根，安装树对外不变；
2. 公共/私有边界必须仍由门禁断言，而非人工约定；
3. 第三方头（tinygltf / tinyobj / stb / nlohmann）不得进入公共头，也不得进入安装产物；
4. 下游代码与 `find_package(SoftRenderer)` 用法零变化。

## 备选方案

### 方案 A：保持两个顶层目录（现状）

- 优点：零改动，ADR-004 原文不动。
- 缺点：两棵近乎同名的树持续误导航；顶层多一个只为 12 个文件存在的目录；边界判据「在 `src/` 下即私有」与「在 `include/` 下即公共」在 io 上仍然对读者不直观。

### 方案 B：单树 + `io/detail/`（选中）

公共声明、`*.cpp` 实现与私有头全部位于 `include/softrenderer/io/`，私有头收进其子目录 `detail/`。

- 优点：一个目录读完 io 的全部内容；「私有」由路径段 `detail/` 表达，可被 CMake 与门禁直接识别。
- 缺点：`include/` 不再等价于「可独立编译的公共头集合」，安装、逐头编译、include 白名单三处都要维护
  「`detail/` 即私有」这条判据；判据写错就会静默把私有头装出去。

### 方案 C：单树但不分 `detail/`

私有头与公共声明平铺在 `io/`，靠文件名清单区分。

- 优点：没有子目录。
- 缺点：安装与逐头编译只能靠一份手写文件名白名单，新增私有头时漏登记就会装出去；
  判据从「结构」退化为「清单」，违反约束 2。

## 决策与理由

采用 **方案 B**。边界判据从「哪个顶层目录」改为「路径中是否出现 `detail/`」，并为此把三条规则落到可执行处：

- 安装：`cmake/install.cmake` 只取 `*.h` 并 `PATTERN "detail" EXCLUDE`；
- 逐头独立编译：`tests/CMakeLists.txt` 的 `public_headers_check` 过滤 `^softrenderer/io/detail/`；
- include 白名单：`tests/architecture/check_boundaries.cmake` 跳过 `io/detail/` 的模块规则，
  并把 `detail/` 列入 io 的禁止项——公共头一旦 include `detail/` 即失败；
- 下游断言：`tests/integration/run_consumer.cmake` 在安装产物里发现 `detail/` 即失败。

选择方案 B 而非 C 的关键理由：判据必须是结构性的，才能被门禁而不是被记性守住。

## 后果与实施影响

- 需要更新的当前态文档：`docs/architecture.md`、`docs/modules.md`、
  `docs/engineering/04-项目文件结构.md`、`docs/engineering/07/08/09`、`docs/project_context.md`、`README.md`、`AGENTS.md`。
- 构建配置：`cmake/targets.cmake` 的 io / third_party_impl 源路径改到 `include/softrenderer/io/`，
  并删掉不再需要的私有 include 目录；`cmake/install.cmake`、`tests/CMakeLists.txt`、
  `tests/architecture/*.cmake`、`.clang-tidy` 的 `HeaderFilterRegex`、CI 覆盖率 extract 与 `.vscode` 的 includePath 同步。
- 兼容性：下游 `#include <softrenderer/io/...>`、`find_package` 用法与安装树布局均不变；无 API/ABI 变化。
- 迁移与回滚：把 12 个文件移回 `src/softrenderer/io/`（私有头移出 `detail/`）并恢复上述配置即可，
  单个提交可整体 revert。
- 验证：`ctest -L packaging` 的 `architecture_boundaries`、`architecture_doc_paths`、
  `consumer_subdirectory` / `consumer_installed`，以及构建期 `public_headers_check`。
