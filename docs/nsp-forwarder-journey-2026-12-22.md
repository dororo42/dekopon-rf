# NSP Forwarder 安装经验总结（2026-12-22）

## 最终结果（用户验证）

**用第三方 prod.keys + n8.io 生成 NSP → 从 HOME 启动 WoPlay 成功、正常使用。**

## 一、为什么 sphaira 转发器会失败

### 证据链

1. **对照实验（决定性）**：同一个 Toronja v0.9.37 NRO
   - applet 模式（hbmenu/Album+R）：正常
   - sphaira 转发器从 HOME 启动：手柄无反应
   → 问题 100% 在转发器，不在 NRO/Atmosphere/手柄

2. **sphaira issue #502**（open，2026-12-16）：
   - "Homebrew applications do not launch when using Sphaira forwarders"
   - 报告者：sphaira 自建转发器启动 homebrew 失败；**DBI 安装的转发器正常**
   - 开发者定位：sphaira 从自己的转发器启动时，若转发器核心数（4 核 mask=0xF）与 app 设置（默认 3 核）不符，会**重启 title 并通过 location resolver 重定向改核心数**；重定向在重启后丢失 → 又启动 sphaira 自己 → app 初始化不完整（手柄无反应）
   - PR #505 修复（1.1.5 合并）：4 核转发器启动 3 核 app 时直接启动，跳过重启

3. **为什么升级 sphaira 1.1.5 后仍失败**：
   - #505 只覆盖"4 核转发器 → 3 核 app"；用户创建的是 **3 核（默认）**
   - 3 核转发器里的 4 核 app 仍需重启，仍会失败（PR #505 注释明说）
   - 更关键：用户使用 sphaira 创建转发器时，sphaira 的 hbl 会做核心检查/重启；这个机制本身有 bug

4. **为什么 GBAStation 正常**：
   - GBAStation 内置 `src/core/forwarder/`（sphaira 派生 fork），但**固定 36-bit/3 核、直接启动**，不依赖 sphaira 1.x 的动态核心检查
   - 其 `ForwarderInstaller.cpp:237` 注释："NPDM 参数保持默认（36-bit / 3 核）"
   - 证明"直接启动、无核心数重启"是正确路径

5. **switch-nsp-forwarder 也失败**：
   - 其 issue #16：用户报告生成的 forwarder 崩溃，但**网页版 n8.io 正常**
   - Switch 端工具生成的 forwarder 模板/NPDM 有缺陷

### 根因结论

sphaira 失败 = **转发器启动时的核心数动态重启机制有 bug**（location resolver 重定向丢失），导致目标 NRO 在错误的进程上下文中初始化，HID/输入读不到。与 NRO 本身、Atmosphere、手柄无关。

### 成功路径的共同点

n8.io / NTON 生成的 forwarder 用**独立模板、直接启动 NRO**（Direct Game Forwarding），没有 sphaira 的核心数重启逻辑 → 与 GBAStation 一样正常。

## 二、prod.keys 经验

- 所有 NRO→NSP 工具（n8.io、NTON、switch-nsp-forwarder、sphaira）**都需要 prod.keys**
- n8.io 缺 prod.keys 时点击生成无反应（源码 `keys-input.tsx` + `(retroarch).tsx`: `if (!(keys instanceof File)) throw`）
- **第三方 prod.keys 可用**：用户用第三方密钥成功生成 NSP 并正常启动 WoPlay
  - prod.keys 多为 Nintendo 全局密钥（非主机唯一），版本足够新即可
  - 主机独有密钥在 title.keys/device key，forwarder 生成一般不需要
  - 风险：版本不匹配（需覆盖 FW 19.0.1）、文件不完整、来源不明
- 最可靠仍是 Lockpick_RCM 从自己 Switch 提取

## 三、新增 NRO 分析

### /data/webdav/WoPlay.nro
- 79,224,566 bytes，SHA256 `c7e6ed2c...`，NRO0 头正确
- 用户称 1.3.0；字符串含 `1.3.1` / `1.3.10` / `1.3.14.3.2.26` 及大量 migration 逻辑（Fronter/logs/migration.log、migration-backups、pending.json）
- 保留 applet mode 警告（"WoPlay cannot run in applet mode"）→ 设计上要求从 HOME 转发器启动

### /data/webdav/woplay-azahar-rf.nro
- 44,508,781 bytes，SHA256 `50d8ee92...`，NRO0 头正确
- **版本 1.1.16**（比分支仓库当前 1.1.15 更新）
- 含 `cores/azahar` / `woplay-azahar-rf.nro` / `azahar-rf` 标识
- **Vulkan 后端**（"Azahar-RF Switch Vulkan depth capture"、"Citra Vulkan"、"CPU JIT"），与本项目 `-DENABLE_VULKAN=OFF` 的 Deko3D-only 构建不同
- 含 WoPlay 集成：`ApplyWoPlayOptions`、`Applied {} WoPlay settings live`、`CN=WoPlay Mic`、`woplay-voice-history`、`woplay_viewer` WebRTC 等

### 对本项目的可完善点

1. **版本对齐**：本项目 woplay-azahar-rf 分支停在 1.1.15，新 NRO 是 1.1.16。可考虑更新分支到对应 commit（但源码仓库 Beliveforever/woplay-azahar-rf 最后推送 12-21，可能尚未包含 1.1.16；需核实）
2. **WoPlay 集成机制**：新 NRO 的 `ApplyWoPlayOptions` / WebRTC 语音 / Viewer 等是本项目 Dekopon 分支没有的。若要对齐，需从 woplay 分支移植，但依赖 GBAStationEX / mesa-switch / woplay_melonDS（均缺失），工作量大
3. **Vulkan 后端**：新 NRO 用 Vulkan（NXVK/ounceVK），本项目用 Deko3D。两者是不同渲染路径，无法简单合并
4. **结论**：本项目 P1 优化（split copy + instrumentation）与 WoPlay 核心是**不同技术路线**。现阶段不建议合并；保持 P1 主线独立验证，woplay 分支仅作源码参考

## 四、经验教训

1. 启动方式是 homebrew 调试的第一嫌疑：applet vs forwarder vs NSP 标题，行为差异巨大
2. sphaira 转发器的核心数重启 bug 是已知问题（#502/#505），升级到 1.1.5 也不完全覆盖
3. 第三方 prod.keys 技术上可行，但需版本匹配
4. 不同 forwarder 工具的实现路径差异很大（sphaira 动态重启 vs n8.io/NTON 直接启动）
5. 对照实验（同一 NRO 不同启动方式）是定位此类问题的最有效方法
