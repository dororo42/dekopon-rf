# 根因确认：sphaira issue #502（2026-12-22）

## 结论

WoPlay / Dekopon 转发器启动后按键无反应的根因是 **sphaira 的转发器启动 bug（issue #502）**，不是应用代码、Atmosphere、手柄或 applet 模式。

## 证据链

- sphaira issue #502（2026-12-16，open）："Homebrew applications do not launch when using Sphaira forwarders" —— 用 sphaira 自己创建的转发器启动 homebrew 失败，返回 sphaira 菜单；**DBI 创建的转发器正常**。
- 开发者 strongt1me 分析（2026-12-17）：
  - 用户转发器实际 4 核（core mask `0xF`），app 默认 3 核
  - sphaira 重启 title 改核心数时，location resolver 重定向丢失
  - 重启后又是普通 4 核 forwarder → 又打开 sphaira，app 永不运行
  - 从**文件浏览器**直接启动 NRO 跳过核心检查 → 正常
  - DBI 转发器不被识别为 sphaira 的 → 直接启动 → 正常
- PR #505 修复（`c4dc70b8`，2026-12-20 合并）：4 核 forwarder 启动 3 核 app 时直接启动，不再重启 title
- sphaira **1.1.5**（2026-12-21 发布）包含修复；用户用的 "GitHub 最新版" 若是 1.1.4 或更早则中招

## 用户环境对照

- FW 19.0.1 / AMS 1.8.0（issue 中是 23.6.0 / 1.12.3，但启动机制相同）
- GBAStation：NSP 标题安装（非 sphaira 转发器）→ 正常
- WoPlay / Dekopon：sphaira 转发器 → 卡住/无输入
- 症状吻合：转发器启动的应用实际未运行，UI 停在欢迎界面/无响应状态

## 解决方案

1. **升级 sphaira 到 1.1.5**，删除所有旧转发器，重新创建（Core Mode 3 默认）
2. 或**用 DBI 创建转发器**（#502 证实正常）
3. 或临时从 sphaira 文件浏览器直接打开 NRO（跳过核心检查）

## 之前修复的重新定位

Core 0 亲和性（47cebd7a）、输入顺序（3c503875）、ROM 加载（e02b04153）都是合理改进，但与本症状**无关**——应用根本没被正确启动。这些改动无需回滚，但不应被视为"手柄修复"。

## 待验证

用户升级 sphaira / 重建转发器后，测试 WoPlay 和 Dekopon 是否恢复。
