# 为什么 woplay-azahar-rf 帧数更强（2026-12-22）

## 结论

**RF 分支有 Toronja 没有的"帧率倍增"技术：Run-Ahead + 游戏专用 60/120 FPS mods**，再叠加 FrameLiveness 冗余消除。Toronja 的优化集中在"消除卡顿"（depth-buffer、shader pipeline），不是"提升帧数上限"。

## 核心差异：优化目标不同

| | Toronja | azahar-rf / woplay-azahar-rf |
|---|---|---|
| 优化目标 | 消除特定场景卡顿（Majora's Mask 9→30fps、Zelda 太阳场景） | **提升整体帧率上限**（Run-Ahead、60/120 FPS mods、帧跳过） |
| 核心机制 | depth-buffer 局部回读、spinlock、shader 缓存 | **FrameLiveness/work-rules** 整套冗余工作消除框架 |
| Vulkan 优化 | 基础 Vulkan/NXVK | skip redundant MSAA resolves、drop resolve-target tile loads |
| 帧率相关 | 无 Run-Ahead | **1-2 frame Run-Ahead + delta RAM rollback** |
| 游戏专用 | 无 | DQ8/Ocarina/Majora's Mask 60/120 FPS mods |

## RF 的关键优化（commit 证据）

### 1. Run-Ahead（1-2 帧预演）—— 最大帧率/延迟优势
- `591c55ea` core/android: implement 1-2 frame Run-Ahead with delta RAM rollback
- `2aff99c1` video_core: add **RunAheadGpuSkipPolicy** to omit display-only GPU work on suppressed replay frames
- `fc899920` lightweight suppressed-frame command-list handover for Run-Ahead
- `718f64c3` optimize Run-Ahead RAM delta hot-set copies and overlap rollback GPU WaitIdle
- 原理：提前模拟 1-2 帧并回滚状态，配合 GPU 跳过被抑制帧的显示工作 → 等效降低延迟、提高响应帧率

### 2. 游戏专用 60/120 FPS mods
- `e7a30060` DQ8 60/120 FPS cutscene softlock fix
- `79b7c74e` Super Mario 3D Land VBlank interval on save-state
- `9fa3232b` Ocarina of Time 3D Ocarina timing in 60/120 FPS mods
- `459a8977` Majora's Mask AudioOcarina_Update gating
- 原理：解除 3DS 原生的 30fps 上限，针对特定游戏修正时序

### 3. FrameLiveness / work-rules（整套冗余消除）
- `7fc69a16` GPU-accelerate split tiled TextureCopy + FrameLiveness mip-size/RepeatedEyeRule coordination
- `1fcb439c` filter unreferenced PICA texture units and detect exact large-mesh viewport overwrites
- `3aa0b977` Vulkan: skip redundant MSAA resolves and drop resolve-target tile loads
- 原理：帧末从"上屏内容+游戏读回"反向回溯，丢弃结果无人消费的 draw/copy/fill（右眼、被覆盖的 fill、无人读的 copy）

### 4. 低延迟调度
- `0707c5de` Low-Latency Pacing and Auto Frame Delay
- `659a3b69` RomFS LRU cache thread-safe + async cold misses

## 为什么本项目（Dekopon）没有这些

- Dekopon 基于 **azahar 上游**（非 azahar-rf），没有 RF 的 FrameLiveness/Run-Ahead/FPS mods
- 我们做的 P1 split copy 只是 RF 众多优化中的**一项**（且 RF 的实现有 GPU 加速+FrameLiveness 协调，我们的是保守 CPU 版）
- 之前评估已确认：移植 FrameLiveness 需 270KB/16 文件 + DrawFacts 框架，是"新建"而非"移植"

## 现实判断

- **woplay-azahar-rf 帧数更强是结构性的**——它站在 RF 分支（343 提交/12 周，生态最活跃）之上，优化深度远超 Dekopon/Toronja
- Toronja 的优势是**稳定性与特定场景卡顿修复**，且前端友好、源码干净
- 用户想要"Vulkan + 最高帧数"→ woplay-azahar-rf 是正确选择；已有可用 NRO（1.1.16，44.5MB）

## 对本项目的影响

- P1 split copy 的价值进一步降低：RF 已有更完整的同类优化（且带 FrameLiveness 协调）
- 若要追帧数，现实路径是**采用 woplay-azahar-rf NRO**（已有成品），而非在 Dekopon 上重建 RF 全套优化
- 本项目 P1 可作为工程实验保留，但不应期待追平 RF 帧数
