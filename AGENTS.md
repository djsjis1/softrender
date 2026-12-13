# AGENTS.md — SoftRenderer 代理入口

> AI 编码代理的项目入口：配置来源、命令、验证授权、环境要求、红线与不可修改范围。只维护这一份。
> 通用流程与语言规则在 `.qoder/rules/`（索引见其中 `工程总纲.md`）；当前态细节以 `docs/` 与代码为准，本文件不复制数字。

## 项目一句话

C++23 教学型 CPU 软件渲染器：公共头 header-only，文件加载编入 `softrenderer_io` 静态库，按组件导出
`SoftRenderer::core / render / scene / io / runtime`（可选 `entt`）。版本号唯一来源是顶层 `CMakeLists.txt`
的 `project(... VERSION)`，不在别处另立版本声明。

## 配置来源（权威）

| 事实 | 权威来源 |
| --- | --- |
| 版本、编译选项、组件开关 | `CMakeLists.txt`、`cmake/targets.cmake`、`cmake/version.cmake` |
| 预设（VS / Ninja / 裸机） | `CMakePresets.json` |
| 第三方版本、来源、许可证 | `third/README.md` |
| 格式化 / 静态分析 | `.clang-format`、`.clang-tidy` |
| CI 与门禁（含覆盖率基线） | `.github/workflows/ci.yml` |
| 架构红线、依赖图、模块职责 | `docs/architecture.md`、`docs/modules.md`、`docs/adr/` |
| 当前验证快照、用例数、性能数字 | `docs/project_context.md` |
| 目录职责 | `docs/engineering/04-项目文件结构.md` |
| 文档总入口 | `docs/README.md` |
| 规则文件 | `.qoder/rules/`（本机个人配置，不入库；其他克隆可能没有） |

## 命令入口（从仓库根目录执行）

```sh
# 配置 + 构建（VS 多配置生成器；Ninja/Makefile 需加 -DCMAKE_BUILD_TYPE=Release）
cmake -S . -B build
cmake --build build --config Release --parallel

# 快速验证：单进程单测 + 三场景像素回归 + 零堆证明
ctest --test-dir build -C Release -L "fast|regression" --output-on-failure
# 完整验证：逐用例 + 架构门禁 + 下游消费工程
ctest --test-dir build -C Release --parallel 4 -LE fast --output-on-failure
# 预设等价写法（构建目录 build/default）：ctest --preset default / full

# 可选基准与压测（默认关闭）
cmake -S . -B build -DSR_BUILD_BENCHMARKS=ON
./build/bin/Release/renderer_stress --quick

# 文档 / 架构门禁单独执行
cmake -DSR_SOURCE_DIR=<仓库根> -P tests/architecture/check_doc_paths.cmake
cmake -DSR_INCLUDE_DIR=<仓库根>/include -P tests/architecture/check_boundaries.cmake

# 示例与练习：必须在仓库根运行，结果写 output/（目录由 output/.gitkeep 保证存在）
./build/bin/Release/stage12_pbr.exe
```

VS 生成器的产物在 `build/bin/Release/`，单配置生成器在 `build/bin/`。工程移动后新建构建目录，不沿用指向旧路径的 `CMakeCache`。

## 本地验证授权

- 构建、运行示例与测试由**用户启动**；未经明确要求，代理只做实现与静态自检，交付如实标注"未编译、未测试"（`工程总纲.md`「授权与变更边界」）。
- 测试失败时先报告原因与修法，经同意再改实现或测试；不得弱化断言、跳过用例或降低门禁。
- Sanitizer 在 Linux CI 执行（MSVC 无 UBSan）；Windows 本地至少完成零警告编译与全部单测。

## 环境要求

- CMake ≥ 3.20，支持 C++23 的工具链；Windows 实测工具链见 `docs/project_context.md`，Linux/macOS 以远端 CI 为准。
- 第三方源码已内置，无需在线下载。实时窗口示例仅 Windows（GDI），非 Windows 平台自动跳过。
- 裸机模式 `-DSR_NO_EXCEPTIONS=ON` 会自动关闭 io / runtime / tests / examples / practice / benchmarks。

## 红线（违反即 CI 失败或评审不通过）

1. **依赖只向下**：math ← core ← resource ← render / scene ← runtime / io 。`include/softrenderer/` 禁止 include `platform/` 或 `<windows.h>`（唯一例外 `rasterizer_fast.h` 的 SSE2 路径）。门禁：`check_boundaries.cmake`、`public_headers_check`、`namespace_sentinel`。
2. **命名空间**：全部公共符号在 `sr`，2D 图元在 `sr::draw2d`；不保留全局别名。
3. **公共入口**：统一 `#include <softrenderer/模块/文件.h>`；`include/softrenderer/io/` 的实现与 `detail/` 私有头不安装，第三方头不外露。
4. **裸机子集**：core / math / render / resource / scene 的公共头零 `throw`、零 RTTI、零线程与文件依赖（GCC/Clang 门禁 `sr_freestanding_headers_check`）。
5. **2D 写入出口**：新增图元与图像合成必须经 `plotBlend`，不得直接 `setPixel`（会绕过 scissor 与混合）。
6. **坐标约定**：右手系 y 向上，`Framebuffer` 原点在左下；`Mat4` 行主序、列向量 `p' = M * p`。
7. **内置日志**：禁止改回 C 可变参（`docs/architecture.md` §6.2 的降级语义是既定契约）。
8. **文档门禁**：当前态文档引用的头文件路径必须真实存在；已删除文件的历史路径只能出现在 `changelog.md`。
9. **覆盖率棘轮**：基线在 `ci.yml`，下调须显式改数字并单独提交。
10. **ADR**：已采纳的不事后修改；决策变化时新建一篇并在旧篇标注"已替代"。

## 不可修改范围

| 对象 | 约束 |
| --- | --- |
| `tests/fixtures/golden/*.png` | 像素回归基准，不得为让测试通过而更新；确需重建时用 `-DSR_UPDATE_GOLDEN=ON` 本地生成并说明依据 |
| `docs/adr/ADR-00*.md` | 已采纳的决策正文不可改写 |
| `third/` | 第三方源码入库；升级或替换按 L 级评估并更新 `third/README.md`，只忽略其构建产物 |
| `ci.yml` 门禁 | 不得删除、跳过或软化；覆盖率基线只能显式调整 |
| `output/` 目录 | 必须保留（示例用 `fopen` 写出、不创建目录）；内容可随时清空 |
| `.qoder/` | 个人工具配置，不入库 |
