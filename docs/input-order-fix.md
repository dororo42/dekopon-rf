# 输入顺序修复（2026-12-21）

## 根因判断（修正）

此前认为 Core 0 硬绑定是手柄无反应的根因（`47cebd7a`）。核实 Toronja 后发现它用**同样的** `PinCurrentThread(CoreFrontend=0)` 却无断联报告，且官方 v2.2.2 同样症状——Core 0 绑定不是根因，降级为预防性改动。

**真正差异**：输入初始化顺序。
- Dekopon（修复前）：`padConfigureInput(1, NpadStandard)` 在 `while` 循环内、**选定 ROM 之后**才调用；borealis shell 菜单有自己的 `SwitchInputManager`（`padConfigureInput(GAMEPADS_MAX, ...)`），循环内的晚调用会覆盖全局 pad 配置 → 菜单输入失效。
- Toronja：`padConfigureInput` + `padInitializeDefault` 在 `Bootstrap()` 后、**菜单循环前**全局调用一次；`StartSixAxis()` 也在循环前，`StopSixAxis()` 在循环后。

## 修复（`3c503875`）

按 Toronja 顺序调整 `src/citra_switch/citra_switch.cpp`：
- `padConfigureInput(1, NpadStandard)` + `padInitializeDefault(&pad)` 移到菜单循环前
- `StartSixAxis()` 移到循环前，`StopSixAxis()` 移到循环退出后
- 移除循环内的重复配置
- 诊断日志改为 "pad configured before menu loop"

## 验证

- GH CI NRO 构建 run `50805350444` success
- 产物 `/data/webdav/Dekopon-RF/dekopon-rf-inputfix.nro`，24,617,516 bytes，SHA256 `5383dd0ceb15e9381af3f962f9dbfd7bc3b77b6d7529439aeb9629e088da138c`，NRO0 头正确
- 诊断字符串已在二进制中确认

## 待用户实机验证

1. 菜单按键是否有反应、能否看到游戏列表
2. 回传 `sdmc:/switch/dekopon/rf-diag.txt`（应含 `ScanGames: complete, N games`）
3. 若仍无反应，需进一步对比 borealis submodule 版本差异（Dekopon 用 `PalindromicBreadLoaf/borealis` dekopon 分支，Toronja 用另一版本）
