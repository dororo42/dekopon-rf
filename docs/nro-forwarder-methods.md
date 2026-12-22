# 将 NRO 安装为 HOME 前端的方法汇总（2026-12-22）

## 背景

- sphaira 1.x 转发器有已知 bug（issue #502）：从自己的转发器启动 homebrew 时，因核心数不匹配重启 title → location resolver 重定向丢失 → app 核心/输入初始化不完整（表现为手柄无反应）
- 对照实验：Toronja v0.9.37 在 applet 模式正常，经 sphaira 转发器启动手柄无反应 → 问题 100% 在 sphaira 转发器
- GBAStation 正常：它用**自己 fork 的旧版 sphaira hbl**（固定 36-bit/3 核，直接启动，无动态核心检查）

## 所有可用方法（按可靠性排序）

### 方法 1：NTON（PC 端，推荐）
- 仓库：`rlaphoenix/nton`（★247），最新 v3.0.1（2026-09-15）
- 机制：**Direct Game Forwarding**（直接启动 NRO，无核心数重启逻辑）——与 GBAStation 的成功路径相同
- 步骤：
  1. PC 安装：`pip install nton[gui]` 或下载 `NTON-v3.0.1-portable.exe`
  2. 准备 `prod.keys`（从自己 Switch 用 Lockpick_RCM 提取，放 `C:\Users\<用户>\.switch\prod.keys`）
  3. 运行：`nton build "D:/switch/toronja.nro"`（自动从 NRO 提取标题/图标，随机 Title ID）
  4. 生成约 1MB NSP，复制到 SD 卡，用 DBI 安装
  5. 从 HOME 图标启动
- 注意：FW 12.0.0+ 支持（含 19.0.1）；有 ban 风险提示（所有 NRO→NSP 通用）

### 方法 2：TooTallNate/switch-nsp-forwarder（Switch 端）
- 仓库：`TooTallNate/switch-nsp-forwarder`（★144）
- 在 Switch 上直接生成并安装 NSP forwarder，无需 PC 和 prod.keys
- 步骤：下载 release NRO → hbmenu 启动 → 按提示选择目标 NRO → 生成并安装
- 机制：需核实是否也有核心数检查（但非 sphaira 系，大概率直接启动）

### 方法 3：用 DBI 安装 sphaira 生成的 forwarder NSP
- #502 报告者明确说："if I install the forwarder using DBI, it works perfectly"
- 即：sphaira 创建 forwarder 时选择导出 NSP（而非直接安装），然后用 DBI 安装该 NSP
- 机制：DBI 安装的 forwarder 不被识别为 sphaira 的，直接启动

### 方法 4：继续用 applet 模式（用户已验证正常）
- Toronja 在 applet 模式正常，测试用途足够
- 缺点：JIT 可能不可用（Dekopon 会提示），性能受限

### 方法 5：GBAStation 内置转发器（仅对 GBAStation 游戏有效）
- `src/core/forwarder/` 是 sphaira 派生，但固定 36-bit/3 核直接启动
- 不能直接给 Toronja 用，但证明"直接启动"路径正确

## 不推荐
- sphaira 1.x 直接用 HOME 转发器启动（#502 bug）
- Root-MtX/Nro2Nsp（2021 年停更，FW 19 兼容性未知）

## 建议
优先方法 1（NTON）或方法 2（Switch 端 forwarder）——都与 GBAStation 一样直接启动 NRO，绕过 sphaira 的核心数重启 bug。
