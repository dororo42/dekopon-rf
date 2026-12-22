# 输入失效根因核实：修正版（2026-12-22）

## 重要信息修正

之前记录"GBAStation 3DS stub 无菜单、由前端直接启动"是**不准确的**。用户澄清：GBAStation 是通过**前端菜单**进入核心的，且前端菜单按键正常、能选游戏并启动核心。

## 修正后的证据矩阵

| NRO | UI 框架 | 前端菜单按键 | 来源 |
|---|---|---|---|
| GBAStation（前端） | borealis | **正常**（能进入 3DS 核心） | 用户实机 |
| WoPlay 1.2.2 | WebView/HTML | **无反应**（卡欢迎界面） | 用户实机 |
| Dekopon 官方 v2.2.2 | borealis | **无反应** | 用户实机 |
| 本项目优化 NRO | borealis | **无反应** | 用户实机 |

## 关键推理

1. **GBAStation 的 borealis 菜单正常** → borealis 框架、libnx HID、主机 Atmosphere、手柄连接**都没问题**。之前的"主机层故障"假设被推翻。
2. **WoPlay（WebView）与 Dekopon（borealis）都无反应** → 不是 UI 框架问题，是这两个应用**共同的启动/环境差异**。
3. 已核实两者与 GBAStation 的**相同点**（排除项）：
   - borealis 输入初始化代码：Dekopon 与 GBAStation **逐行相同**（`padConfigureInput(GAMEPADS_MAX, NpadStandard)`、`hidSetNpadJoyHoldType`、`hidSetNpadHandheldActivationMode`、`padInitialize` 全部一致）
   - applet 类型：Dekopon 与 GBAStation 都是 `AppletType_Application`
   - Core 0 绑定：Toronja 也用同样绑定且正常
4. **剩余差异**：
   - 用户目录/配置路径不同（Dekopon `sdmc:/switch/dekopon/`，WoPlay `sdmc:/woplay/`）
   - **启动方式**：用户是从哪里启动这些 NRO 的？如果 Dekopon/WoPlay 与 GBAStation 用不同启动器（hbmenu vs 前端转发器），可能导致进程权限/applet 状态不同
   - **WoPlay 卡欢迎界面**：WebView 应用的首次运行可能需要联网/账号，按键无反应可能是 UI 未加载完（不是输入问题）

## 新的排查方向（优先级）

1. **启动方式对比**：确认 GBAStation 前端、Dekopon、WoPlay 三者是否从同一位置、用同一方式启动（Album + R / hbmenu / 转发器）。这是目前最大差异。
2. **WoPlay 欢迎界面**：WebView 首次运行可能需要联网下载资源或登录；卡欢迎界面可能是网络/账号问题而非输入。检查 SD 卡上 WoPlay 的 config 是否完整。
3. **Dekopon 配置状态**：用户目录 `sdmc:/switch/dekopon/` 是否有完整 config？之前 borealis.log 显示 `zh-Hans` locale 与 font 缺失（`romfs:/i18n/zh-Hans`、`romfs:/font/font.ttf`），可能导致 UI 异常。
4. **回传诊断**：`dekopon-rf-inputfix.nro` 的 `rf-diag.txt` 应显示 `ScanGames: complete`，若有则说明输入层已工作、只是 UI 显示问题。

## 结论

**不能确定是单一根因**。GBAStation 正常证明主机环境没问题；问题在 Dekopon/WoPlay 各自的启动或配置。已做的三处修复（Core 0、输入顺序、ROM 加载）都是合理改进但**未验证命中根因**。下一步需要用户实机数据（diag 日志 + 启动方式对比），而不是继续盲改代码。
