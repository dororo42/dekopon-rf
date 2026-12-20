# Dekopon 菜单输入失效修复（2026-12-20）

## 根因

Dekopon 的 `main()` 用 `PinCurrentThread(CoreFrontend)` 把主线程**硬绑定**到 Core 0（`horizon_thread.h:13` `CoreFrontend = 0`，`TryPin()` 用 `svcSetThreadCoreMask` 设 ideal_core=0、mask=0x1）。

对照 GBAStation 3DS stub（`ThreeDSStubMain.cpp`，在同机正常）：
```cpp
// Horizon reserves Core 0 for this application configuration.
constexpr u32 kApplicationCoreMask = 0xE;
svcSetThreadCoreMask(CUR_THREAD_HANDLE, 1, kApplicationCoreMask); // ideal_core=1, mask=Core1-3
```

新版 Atmosphere 把 Core 0 保留给系统工作。Dekopon 硬绑 Core 0 会与 borealis UI/HID 线程争抢，导致：
- 手柄按键无反应（HID 读取线程饿死）
- 库扫描卡在"寻找游戏中"（后台扫描线程饿死）
- **官方 v2.2.2 同样症状**（同样有硬绑定），排除 P1 改动

## 修复

commit `47cebd7a`：主线程改为 `PinCurrentThreadAffinity(1, 0x7)` —— 优先 Core 1、affinity 保留 Core 0-2。兼容旧 Atmosphere，同时避开新版对 Core 0 的保留。

## 验证

- GH CI run `50631187575` success（Build NRO + Upload NRO）
- 修复版 NRO：`/data/webdav/Dekopon-RF/dekopon-rf-corefix.nro`
  - 24,617,516 bytes，SHA256 `bfa2f4814e8ab83cf49dd546f8fb7ee33fef4c13925e469c5b1f179cf5689954`，NRO0 头正确
- 该版本同时包含：ROM 加载修复（`e02b04153`）、SD 卡诊断日志（`7ec52836c`）、`ScanGames()` 阶段诊断（`470974f1`）

## 待用户验证

1. 用 `dekopon-rf-corefix.nro` 启动，测试菜单按键是否有反应、能否看到游戏列表
2. 回传 `sdmc:/switch/dekopon/rf-diag.txt`（含输入初始化、ScanGames 各阶段、controller 状态变化）
3. 若仍无反应，进一步排查 borealis 输入层（submodule 版本差异）
