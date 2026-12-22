# 改造 woplay-azahar-rf 增加 Toronja 前端可行性（2026-12-22）

## 结论

**技术上可行（都是 Azahar 系），但工作量大且需私有依赖，不建议**。两套前端是完全不同的架构，不能简单替换。

## 核实结果

### 1. 前端架构完全不同

| | woplay-azahar-rf | Toronja |
|---|---|---|
| 入口 | `src/citra_switch/main.cpp` | `src/citra_switch/citra_switch.cpp` |
| 菜单 | WoPlay native Vulkan menu（`woplay_menu.cpp`, 17KB + `vulkan-menu.o` 来自 woplay-sdk） | borealis（`shell/` 目录，`brls::Application`） |
| 渲染耦合 | 菜单与 Vulkan 渲染器深度绑定（`#include "vulkan_pause.h"`、`renderer_vulkan.h`） | 菜单用 borealis，走 deko3d/Vulkan |
| 依赖 | `woplay-sdk/tools/cores/native`（404 私有） | 公开 |

woplay 前端的 `#ifdef AZAHAR_WOPLAY_MODULE` 分支包含 `woplay_lan.h`、`woplay_controls.h`、`native_game.h`、`woplay_effects.h`——这些全是 WoPlay 专有，Toronja 没有。

CMake 强制：`target_sources(citra_switch PRIVATE woplay_menu.cpp woplay_lan.cpp "${WOPLAY_NATIVE_BUILD}/vulkan-menu.o")`——菜单目标文件来自私有 SDK。

### 2. 核心层可以用 Toronja 前端替换的路径

理论上：
1. 关闭 `AZAHAR_WOPLAY_MODULE`（`option(... OFF)`）
2. 用 Toronja 的 `citra_switch.cpp` + `shell/` 替换 woplay 的 `main.cpp` + `woplay_menu.cpp`
3. 保留 RF 的优化核心（`src/video_core/`、`src/core/`）
4. 需要适配：CMakeLists、入口函数、ROM 加载路径、UI 与 Core 的交互接口

**障碍**：
- woplay 分支的 `src/citra_switch/` 已被 WoPlay 化（settings_menu、input、controls 都有 WoPlay 扩展）
- Toronja 的 shell 依赖自己的 `config.cpp`/`settings_registry.cpp`，与 RF 的设置键可能不一致（RF 新增 Run-Ahead/FPS mods 设置）
- Toronja 的 `video_core` 与 RF 的 `video_core` 有分叉（RF 有 FrameLiveness/RunAheadGpuSkipPolicy），前端调用的接口可能不匹配

### 3.  Private 依赖仍是硬阻塞

即使替换前端，woplay-azahar-rf 的构建仍需：
- `woplay-core-sdk`（404）
- `woplay_vulkan_menu_bundle` target（来自私有 SDK）
- `cast-transport`（WebRTC，需 libdatachannel）

若关闭 `AZAHAR_WOPLAY_MODULE` 可绕过部分，但那就失去了 WoPlay 特色——剩下的只是 RF 核心 + 自造前端，等于"从零做 Switch 移植"。

## 可行方案对比

### 方案 A：woplay 核心 + Toronja 前端（用户提问）
- 工作量：大（前端替换 + 核心接口适配 + 构建系统重写）
- 依赖：仍需解决 woplay-sdk 或关闭模块
- 收益：Toronja 前端 + RF 帧数
- 风险：高（两套代码分叉已久，接口不匹配）

### 方案 B：Toronja 核心 + RF 三项优化（之前评估）
- 工作量：中-大（FPS mods 易，Run-Ahead 中，FrameLiveness 难）
- 依赖：公开
- 收益：Toronja 稳定性 + RF 帧数
- 风险：可控（渐进实施）

### 方案 C：直接用 woplay-azahar-rf 1.1.16 NRO
- 工作量：零
- 依赖：已有成品
- 收益：RF 全部帧数优势
- 风险：低（用户已验证 WoPlay 前端可用）

## 建议

**不推荐方案 A**。如果目标是"Toronja 前端 + RF 帧数"，方案 B 更现实（从 Toronja 出发加 RF 优化，依赖全公开）。如果目标是"最高帧数"，方案 C 最直接（已有 NRO）。

## 备注

- 这是第二次评估"混合前后端"（上次是 Toronja 前端 + woplay 后端），两次结论一致：NRO 是单体编译，前后端深度耦合，不能简单拼装
- 唯一真正可组合的是**源码级移植**（把一方的优化代码搬到另一方），而非二进制级拼装
