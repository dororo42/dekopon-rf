# 将 RF 三大帧数优势移植到 Toronja 的可行性（2026-12-22）

## 结论

**理论上可以，但代价差异巨大**：FPS mods 最易（纯数据），Run-Ahead 中等（5k+ 行但自包含），FrameLiveness 最难（470KB 新框架）。建议按此顺序渐进实施，且**先做最易的 FPS mods**。

## 核实结果

Toronja 源码中**三项框架全都没有**（搜索 `run_ahead`/`frame_liveness`/`work_rule`/`fps_mod` 均为 0）。

### 项 1：游戏专用 60/120 FPS mods —— 可行且最简单

**本质**：纯 IPS 二进制补丁 + mod.ini 文本，不是 C++ 代码
- 路径：`src/android/app/src/main/assets/bundled_mods/<titleid>/fps60|fps120/{code.ips,mod.ini}`
- 覆盖大量游戏（0004000000030100 等）
- 每个 mod 是几字节到几百字节的 IPS 补丁

**移植路径**：
1. 把 `bundled_mods` 目录复制到 Toronja 的对应 assets 位置
2. 核心的 IPS 应用机制（cheat engine）在 Azahar/Toronja 都有（`src/core/cheats/`），无需改
3. 需要在 Switch 前端暴露 mod 选择 UI（Toronja 有 cheats UI 基础）

**风险**：低（纯数据），但需实机验证每个游戏的补丁兼容性

### 项 2：Run-Ahead（1-2 帧预演）—— 中等难度

**规模**：
- `591c55ea` 初始实现：**5,046+/121-，101 个文件**（含 Android UI）
- `fc899920` suppressed-frame handover：95+/12-，8 文件
- `718f64c3` RAM delta 优化：131+/41-，5 文件
- `2aff99c1` RunAheadGpuSkipPolicy：850+/16-，10 文件

**依赖**：
- 核心：`src/core/` 的 delta RAM rollback + checkpoint
- GPU：`src/video_core/` 的 frame_liveness + RunAheadGpuSkipPolicy
- 音频：`audio_core` 的 Run-Ahead 音频同步（后续多个 fix commit）
- UI：Android 前端的 quick settings（Switch 端需重写为 borealis UI）

**移植路径**：
1. 核心层（core + video_core + audio_core）：约 2,000 行，与平台无关，可移植
2. 跳过 Android UI 部分（101 文件里大部分是 Kotlin）
3. 在 Toronja 的 Switch 前端加设置项（复用 settings_registry.cpp）

**风险**：中高——Run-Ahead 有多个后续 fix commit（音频失真、rollback crash、VMA leak），说明实现复杂易错

### 项 3：FrameLiveness / work-rules —— 最难

**规模**：约 **473,834 bytes**（470KB）跨 16 文件
- `frame_liveness.h/.cpp`（84KB）、三个规则（80KB）、liveness 子框架（40KB）、DrawFacts、多个 policy 头文件

**依赖**：需要 `DrawFacts` 抽象（`MayOverwriteColour`、`CoversViewport`、`StateHash`、`CopiesPixels` 等 10+ 虚函数），Toronja 的 `pica_core` 完全没有这些接口

**移植路径**：这是"新建"而非"移植"——需先给 Toronja 的 pica_core 加 DrawFacts 抽象，再搬整个框架

**风险**：高——误判 liveness 会导致贴图缺失/黑块/错误阴影，RF 自带 Verify 诊断模式说明误判真实存在

## 建议优先级

1. **先做 FPS mods**（低风险、见效快）：复制 bundled_mods 到 Toronja，加 Switch UI，实机验证 Zelda/Mario 系列
2. **再做 Run-Ahead 核心层**（中风险）：只搬 core/video_core/audio_core，跳过 Android UI
3. **FrameLiveness 最后做**（高风险）：除非前两项做完后仍需性能，且愿意投入大量时间

## 现实提醒

- Toronja 已有 Zelda 特定优化（depth-buffer 局部回读），与 FPS mods 互补
- 用户已有 woplay-azahar-rf 1.1.16 NRO（含全部三项）——如果目标是"最高帧数"，直接用它比改造 Toronja 更实际
- 改造 Toronja 的意义在于：得到"Toronja 的稳定性 + RF 的帧数"，但需要持续维护（RF 每周都在更新）

## 前置

- Toronja 需要重新构建（NXVK 工具链 + 源码 fork）
- 需要实机 A/B 测试验证每项优化的效果
