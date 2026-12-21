# Toronja 手柄断联/shell 输入核实（2026-12-21）

## 结论

**Toronja 没有相关 issue/PR，也没有专门的"手柄断联"修复**。但其 shell 初始化顺序与 Dekopon 有关键差异，可作为参考；Core 0 硬绑定两者相同——这削弱了"Core 0 是根因"的假设。

## 核实结果

### 1. issue/PR 搜索

`search/issues` 对 `controller` / `input` / `disconnect` / `joycon` / `handheld` + `repo:Olmectron/toronja` **全部返回 0 结果**。仓库无相关 issue/PR。

### 2. Core 0 硬绑定：两者相同

- Toronja `citra_switch.cpp:668`：`PinCurrentThread(CoreFrontend)`，`CoreFrontend = 0`（`horizon_thread.h:12`）。
- Dekopon 修复前：`PinCurrentThread(CoreFrontend)`，完全相同。
- 我们已把 Dekopon 改为 `PinCurrentThreadAffinity(1, 0x7)`（`47cebd7a`）。

**关键推理**：用户反馈官方 v2.2.2 与本项目旧版同样手柄无反应；Toronja 用同样的 Core 0 硬绑定却在社区无断联报告 → Core 0 绑定**不太可能是根因**。我们的 `47cebd7a` 修复可能无效，应视为"未验证的实验"。

### 3. 真正的差异：输入初始化顺序

| 步骤 | Dekopon（修复前/后） | Toronja |
|---|---|---|
| `PinCurrentThread` / Affinity | 518 | 668 |
| `Bootstrap()` | 528 | 675 |
| `padConfigureInput(1, NpadStandard)` | **569（while 循环内，进入游戏前）** | **682（Bootstrap 后、菜单循环前，全局一次）** |
| `padInitializeDefault` | 570（循环内） | 683 |
| `hidInitializeTouchScreen` | 538（Bootstrap 后） | 685 |
| `StartSixAxis` | 571（循环内） | 686 |
| `InitializeInput` | 545 | 688 |

**核心差异**：Toronja 在**进入菜单循环前**就调用 `padConfigureInput` + `padInitializeDefault`；Dekopon 只在**选定 ROM、进入游戏前**才调用（`while` 循环内）。borealis 的 shell 菜单虽然自己有 `SwitchInputManager`（`padConfigureInput(GAMEPADS_MAX, ...)`），但 Dekopon 的 `padConfigureInput(1, NpadStandard)` 在循环内晚调用，**可能覆盖/冲突** borealis 的全局 pad 配置，导致菜单输入失效。Toronja 把它提前到菜单前，避免了这个冲突。

### 4. 建议

1. **移植 Toronja 顺序**（高优先级）：在主循环前加 `padConfigureInput(1, NpadStandard)` + `padInitializeDefault(&pad)`，并将循环内的调用移除；保持与 Toronja 一致的初始化顺序。
2. **Core 0 修复重新评估**：`47cebd7a` 保留（无害），但不再视为根因修复；若 Toronja 顺序修复有效，可在交接中标注 Core 0 改动为"预防性"。
3. **实机验证**：新构建后若菜单按键恢复，则根因是 pad 配置顺序；回传 `rf-diag.txt` 确认扫描阶段。

## 备注

Toronja 的 shell 也用 borealis（与 Dekopon 同框架），但无独立 issue 记录输入问题；其初始化顺序是社区可用版本的事实标准，值得直接对齐。
