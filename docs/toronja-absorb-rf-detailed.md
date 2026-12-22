# Toronja 吸收 RF 性能提升：详细路线（2026-12-22）

## 总览

Toronja 与 RF 同为 Azahar 系，但核心层已分叉。三项优化的代码规模与耦合度差异极大，必须分阶段实施。

| 优化项 | 代码规模 | 耦合深度 | 前置条件 | 风险 |
|---|---|---|---|---|
| 1. BundledMods (60/120 FPS) | 24KB C++ + 81 个 IPS + mod.ini | 低（新增独立模块） | 无 | **低** |
| 2. Run-Ahead | 5k+ 行 / 101 文件 / 19 commit 链 | **极高**（kernel/JIT/audio/HLE） | 大量核心重构 | **高** |
| 3. FrameLiveness | 470KB / 16 文件 | 高（需 DrawFacts 抽象） | 新建 pica_core 接口 | **高** |

## 阶段 0：建立构建能力（前置）

Toronja 需重新构建（当前只有 release NRO）：
- 依赖：NXVK（Switch 1 Vulkan）+ libuamrt + deko3d-ex（Torch 保留 Deko3D）
- 已核实 NXVK 公开（PalindromicBreadLoaf/nxvk，Mesa 26.2.2），容器构建
- Toronja 源码 `docker/switch2/patches/` 有 dynarmic 补丁
- 需要在 GH Actions 建 Toronja 专用 workflow（类似本项目 rf-switch-nro.yml）

## 阶段 1：BundledMods（60/120 FPS）—— 首推

### 实现机制（核实）

RF 的 FPS mods 不是简单 IPS 文件，而是完整子系统：
- `src/core/file_sys/bundled_mods.cpp/.h`（24KB，C++ 核心）
- `src/android/.../BundledMods.kt`（Android 解包资源到 app storage，然后 `NativeLibrary.setBundledModsRoot()`）
- `src/android/assets/bundled_mods/<titleid>/fps60|fps120/{code.ips,mod.ini}`（81 个IPS）
- 核心在游戏启动时按 mod.ini 匹配 exheader SHA-256，应用 IPS 补丁
- 游戏设置存 mod id（如 "fps60+freecam"，最多一个 fps mod + 任意 addon）

### 移植步骤

1. 复制 `src/core/file_sys/bundled_mods.cpp/.h` 到 Toronja（无依赖冲突——Toronja 无此文件）
2. 复制 81 个 IPS + mod.ini 到 Switch 端资源目录（romfs 或 SD 卡 `sdmc:/switch/toronja/mods/`）
3. 在 Toronja 的 `src/citra_switch/` 加：
   - 启动时设置 mods root（替代 Android 的 `setBundledModsRoot`）
   - 设置菜单加 mod 选择器（复用 `settings_registry.cpp`）
4. 在 Core 启动路径调用 BundledMods 应用（RF 在 `Core::System::Load` 附近）

### 游戏支持（从 mod.ini 统计）

覆盖 Zelda Ocarina/Majora、Super Mario 3D Land、DQ8、Pokemon 等热门游戏。mod.ini 含 exheader SHA-256 → 需确认 Toronja/azahar 上游的 exheader 计算与 RF 一致（同源，大概率一致）。

### 风险

- 低：纯新增模块，不改核心
- 需逐游戏验证 IPS 补丁兼容性（尤其不同地区版本）

## 阶段 2：Run-Ahead —— 高风险，需评估

### 真实规模（核实）

不是一个 commit，而是 **19 个提交的连续链**（12-18 至 12-19）：
- 初始 `591c55ea`：5,046+/121-，**101 文件**
  - `src/core/`: **64 文件**（kernel/handle_table/shared_memory/vm_manager/thread/IPC、ARM JIT、HLE service）
  - `src/audio_core/`: 8 文件
  - `src/video_core/`: 7 文件
  - `src/android/`: 14 文件（UI，可跳过）
  - `src/common/`: 2 文件
- 后续 18 个 fix commit：
  - audio distortion on rollbacks (`b465a453`)
  - audio 1:1 sync (`bc1193d1`)
  - rollback crashes/freezes/handle/VMA leaks (`596e3257`)
  - pacing drift / small FS reads during speculation (`359e5f0c`)
  - flat Run-Ahead serializer (`8fc35b08`)
  - RunAheadController extraction (`2a10216f`)
  - 2f step-down anti-flap backoff (`60a78d7c`)
  - ...等

### 核心依赖

- `src/core/run_ahead_controller.h`（RF 新增）
- `Core::System::run_ahead` 成员 + `NoteRunAheadFrameBoundary()` / `IsRunAheadSpeculating()` / `IsRunAheadActive()`
- speculation 期间：disk writes 和 VMA remaps 必须 defer/abort（`IsRunAheadSpeculating()` 检查散落 core 各处）
- kernel 层：client_port/handle_table/hle_ipc/shared_memory/vm_manager 都加了 speculation 感知
- audio_core：rollback 时的音频状态恢复

### 移植难度

**极高**。这不是"搬一个模块"，而是**修改模拟器内核的每一层**。RF 自己花了 2 天 + 18 个 fix commit 才稳定。

### 建议

- 不推荐在 Toronja 上移植 Run-Ahead
- 除非用户愿意投入 1-2 周并承担稳定性风险
- 替代：如果一定要 Run-Ahead，直接用 woplay-azahar-rf NRO（已有）

## 阶段 3：FrameLiveness —— 最高风险

### 规模（核实）

约 470KB / 16 文件：
- `frame_liveness.h/.cpp`（84KB）
- 三个规则（RepeatedEyeRule/RepeatedRunRule/TwinPassRule）约 80KB
- liveness 子框架约 40KB
- `DrawFacts` 抽象（`pica_core.h` 10+ 虚函数）
- 多个 policy 头文件

### 核心依赖

- 需要 `DrawFacts`：`MayOverwriteColour`、`CoversViewport`、`StateHash`、`CopiesPixels` 等
- Toronja 的 `src/video_core/pica/pica_core.h` **没有这些接口**（核实）
- 需要给 `pica_core` 加抽象层 → 影响所有 draw 调用点

### 风险

- 误判 liveness → 贴图缺失/黑块/错误阴影
- RF 自带 Verify 诊断模式说明误判真实存在
- 470KB 新代码 + 核心接口重构，工作量远超阶段 1

### 建议

- 不推荐移植全套
- 替代：只移植 Toronja 缺的**单项**优化（如 "skip redundant MSAA resolves" commit `3aa0b977`，只改 Vulkan 后端几个文件）

## 推荐实施顺序

```
阶段 0：建 Toronja GH Actions 构建（1-2 天）
   ↓
阶段 1：BundledMods（2-3 天）
   ↓ 实机验证 60/120 FPS 游戏
阶段 1.5：单项 Vulkan 优化（1 天，如 MSAA resolve skip）
   ↓
阶段 2/3：不推荐（除非阶段 1 后仍需性能）
```

## 验证方法

1. 建立基线：Toronja 原版 NRO 跑 Zelda/Mario，记录 FPS + frame time
2. 阶段 1 后：同游戏 + FPS mod，对比 FPS
3. 检查画面正确性（FPS mods 可能有时序问题）

## 现实提醒

- 用户已有 woplay-azahar-rf 1.1.16 NRO（三项全有），若目标是"最高帧数"，它是现成答案
- Toronja 吸收 RF 的意义：Toronja 的**前端稳定性 + Zelda 深度优化** + RF 的 **FPS mods**
- 只做阶段 1 就能获得大部分收益（60/120 FPS mods 是帧数翻倍的直接手段）

## 备注

所有核实基于 GitHub API 实时查询：
- RF commit 链：`rfandango/azahar-rf` experimental 分支
- Toronja 源码：`Olmectron/toronja` main 分支
- 两者同为 Azahar 后代，核心文件路径高度一致，但内容已分叉
