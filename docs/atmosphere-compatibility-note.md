# Atmosphere 版本与"手柄无反应/找不到游戏"关系核实（2026-12-20）

## 用户新证据

用户报告：**官方 v2.2.2-stable 与本项目优化 NRO 症状完全相同**——手柄按键无反应、菜单"寻找游戏中"从未进入游戏。这是决定性证据：问题不在 P1 改动（P1 改动仅涉及 rasterizer/surface/savedata/CI/docs，未触及 HID/输入）。

## 是否与 Atmosphere 版本有关：核实结果

### 直接证据（无）
- Dekopon README 与 release notes **未声明任何 Atmosphere/Hekate/固件版本要求**（`grep -i atmosphere README.md` 无结果）。
- Dekopon 仓库 issue 搜索 `atmosphere` = **0 结果**；无已知 Atmosphere 兼容性 bug。
- Atmosphere 仓库搜索 `hid input joycon` 仅 3 个无关 issue（layered FS、输入重定向、摇杆死区），无 HID 服务兼容性问题。

### 技术判断
- 两个不同来源的 NRO（官方 + 本项目）在**同一台机器**上同样症状 → 更可能是**共同环境因素**，而非某个 NRO 的构建差异。候选因素按可能性排序：
  1. **Switch 系统/Atmosphere 的 HID 服务状态**：homebrew 的 `pad*` API 依赖 `hidInitialize()` 初始化 HID 服务。Dekopon 源码中未发现显式 `hidInitialize()` 调用（只看到 `hidInitializeTouchScreen()` 与 `hidInitializeSevenSixAxisSensor()`）。某些 Atmosphere/固件版本对 applet 模式下 HID 自动初始化行为更严格；若 HID 服务未初始化，所有按键读不到 → 菜单无反应。
  2. **手柄在系统侧未正确配对/连接**：进入 homebrew NRO 后 Joy-Con 断联，可能是蓝牙配对问题（用户已排除手柄硬件故障，但未排除系统配对）。
  3. **ROM 目录/文件问题**：默认 `sdmc:/switch/dekopon/roms/` 与用户放置位置一致；"寻找游戏中"可能是扫描慢/卡住，但按键无反应使用户无法验证结果。
- **不能断定 Atmosphere 版本是原因**：没有直接证据。只能说"主机环境（含 Atmosphere）是共同变量"。

## 可执行排查步骤（给用户）

1. 在 Atmosphere 下启动 **hbmenu**，测试按键是否正常 → 区分系统/HID 层 vs Dekopon NRO 层。
2. 在 Atmosphere 的 **system settings → Controllers** 确认 Joy-Con 已连接且校准正常。
3. 换用**官方 hpak 安装的 Dekopon**（而非手动复制 NRO）测试 —— 排除 NRO 启动方式/权限差异。
4. 更新/降级 Atmosphere 到 Dekopon 社区常用版本再试（需用户自行决定版本）。
5. 回传 `sdmc:/switch/dekopon/rf-diag.txt` —— 新诊断版已加 `ScanGames()` 各阶段日志，能确认扫描是否完成、roms_dir 是否正确。

## 新增诊断版 NRO

`/data/webdav/Dekopon-RF/dekopon-rf-scan-diag.nro`（SHA256 `f58ffd3bc886c350c4bebd612abbf4e1b11668a86aa73e1c22c068c042b91578`，GH run `50624222323`），在 `rf-diag.txt` 中记录：
- `[RF-DIAG] ScanGames: start`
- `roms_dir='...' recursive=...`
- `cache loaded`
- `ScanDirectory done, N games`
- `ScanInstalled start/done`
- `complete, N games, ...`

请用此版本运行后回传 `rf-diag.txt`，即可确认扫描卡在哪一步。
