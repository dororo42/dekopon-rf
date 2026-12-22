# 输入失效根因：applet 模式 vs application 模式（2026-12-22）

## 决定性证据

从 WoPlay NRO 提取到明确警告（offset 0x2161000 附近）：
```
WoPlay cannot run in applet mode. Continuing could crash Atmosphere.
Create a WoPlay forwarder with DBI or sphaira, then launch it from HOME.
Press A or B to close.
WoPlay 无法在小程序模式下运行 继续启动可能导致大气层崩溃
请使用 DBI 或 sphaira 为 WoPlay 生成前端 然后从 HOME 菜单的 WoPlay 图标启动
```

Dekopon 源码同样有 applet 模式限制：
- `citra_switch.cpp:534`：`"Applet mode: JIT unavailable. Relaunch dekopon via Album + R."`
- `emulation.cpp:437`：`"jitCreate failed: dekopon was launched in applet mode."`
- `shell.cpp:88`：`if (appletGetAppletType() != AppletType_Application) return;`（ applet 模式不设置焦点/wireless 优先级）

## 根因

用户从 **hbmenu（Album + R）启动 NRO → applet 模式**：
- JIT 内存不可用（Dekopon 回退软件渲染，WoPlay 初始化失败）
- 输入/触摸服务受限 → 按键与屏幕点击无反应
- 应用可能显示欢迎界面但无法处理任何输入

用户从 **HOME 菜单转发器启动 → application 模式**：
- 完整权限，JIT 可用，输入正常

## 为什么 GBAStation 正常

GBAStation 源码有 `src/core/forwarder/`（sphaira 派生），**自带转发器生成功能**，用户从 HOME 菜单图标启动 → application 模式。用户报告"通过 GBAStation 前端进入核心"正常，正是因为前端运行在 application 模式。

## 证据矩阵（修正后）

| 应用 | 启动方式 | 模式 | 输入 |
|---|---|---|---|
| GBAStation 前端 | HOME 转发器 | application | 正常 |
| WoPlay 官方 | hbmenu（推测） | applet | 全部无反应（含触摸） |
| Dekopon 官方 v2.2.2 | hbmenu（推测） | applet | 无反应 |
| 本项目 NRO | hbmenu（推测） | applet | 无反应 |

## 解决方案（无需改代码）

**为 WoPlay 和 Dekopon 生成 HOME 菜单转发器**：
1. 用 **DBI** 或 **sphaira** 安装 NRO 为 forwarder（生成 `sdmc:/switch/XXX.nro` 图标 + 转发到实际 NRO）
2. 从 **HOME 菜单**图标启动（不是 hbmenu / Album + R）
3. 验证：Dekopon 启动后不应显示 "Applet mode: JIT unavailable" 提示；WoPlay 不应显示 applet mode 警告

**注意**：WoPlay 的提示已经明确说"Create a WoPlay forwarder with DBI or sphaira, then launch it from HOME"。

## 已做修改的重新定位

之前的三项应用内修复（Core 0 亲和性 `47cebd7a`、输入顺序 `3c503875`、ROM 加载 `e02b04153`）在 applet 模式下**无法验证效果**——因为根本问题是启动模式不对。这些改动本身合理（与 Toronja 对齐），但需要在 application 模式下重新测试。

## 结论

**停止改代码**。请用户用转发器从 HOME 启动，这是两个应用官方要求的启动方式。
