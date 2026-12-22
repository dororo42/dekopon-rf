# 环境核实与转发器建议（FW19.0.1 / AMS1.8.0）

## 用户环境

- Switch 固件 19.0.1
- Atmosphere 1.8.0
- GBAStation：**直接从 HOME 启动**（NSP 标题安装，非 sphaira 转发器）→ 正常
- WoPlay / Dekopon：sphaira 转发器，创建时默认选项 → 按键/触摸无反应
- 其他按键正常，测试 diag 文件待提供

## CoreMode 核实

sphaira 的 `CpuCoreMode` 枚举只有两个值（`sphaira/include/utils/core.hpp`）：
```cpp
enum class CpuCoreMode : u8 {
    Three = 3,  // 默认
    Four = 4,   // 高级：4 核，Core 3 与系统服务共享
};
```
**没有 0**。用户记忆中的"创建是 3"就是默认值 "3 (Default)"，**不需要也不能改成 0**。CoreMode 不是问题。

## 真正的差异：NSP 标题 vs sphaira 转发器

| | GBAStation | WoPlay / Dekopon |
|---|---|---|
| 启动方式 | NSP 标题（真实 title） | sphaira 转发器（hbl + title takeover） |
| 进程权限 | 完整 application 权限 | 转发器代理加载，权限受转发器配置约束 |

sphaira 转发器通过 `envSetNextLoad` 链式加载目标 NRO，目标 NRO 运行在转发器的进程上下文中。转发器的若干配置会影响目标 NRO：
- `svc_debug_mode`（默认 Automatic）
- `profile_selection`（默认 false）
- `address_space`（默认 Bit36）
- `screenshot` / `video_capture`（默认 true）

**最可能的原因**：sphaira 转发器在 FW19.0.1 + AMS1.8.0 下，对目标 NRO 的某些 svc 权限（JIT/HID/GPU）代理不完整，而 NSP 标题安装没有这层代理 → GBAStation 正常。这也解释了为什么 WoPlay（ImGui，需要 GPU/JIT）和 Dekopon（borealis，需要 JIT）都异常，而 GBAStation（轻量）正常。

## 可立即尝试的方案（按优先级）

1. **把 WoPlay / Dekopon 也安装为 NSP 标题**（与 GBAStation 相同方式）：
   - 用 DBI 的 "Install NRO as NSP" 或 sphaira 的 NRO→NSP 安装功能
   - 从 HOME 图标启动
   - 这是最可能直接解决问题的方案

2. **重建 sphaira 转发器并调整选项**：
   - Svc Debug Mode：从 Automatic 改为 **Permanent**（若可选）
   - Profile Selection：尝试勾选（给目标 NRO 独立 profile）
   - Address Space：保持 Bit36
   - Screenshot / Video Capture：关闭（减少权限占用）
   - Core Mode：保持 3（默认，已是正确值）

3. **验证诊断**：等用户回传 `dekopon-rf-inputfix.nro` 的 `rf-diag.txt`，确认输入事件是否到达应用层。

## 结论

**CoreMode 不需要改（没有 0）**。根本差异是 NSP 标题 vs sphaira 转发器。优先把两个应用安装为 NSP 标题测试。
