# NRO 安装为 NSP 标题的具体步骤（2026-12-22）

## 重要纠正

**DBI 没有 "Install NRO as NSP" 菜单项**。DBI 的主菜单只有：
- Browse SD Card / USB0 Drive（安装 NSP/NSZ/XCI/XCZ）
- Install title from DBIbackend
- Install title from Gamecard
- Home server
- Browse installed applications / tickets / saves
- Run MTP responder / FTP server

DBI 只能安装**已经是 NSP 格式**的文件，不能把 NRO 转成 NSP。之前建议"DBI 的 Install NRO as NSP"是错的。

## 可行的 NRO→NSP 工具

### 方案 A：NTON（PC 端，推荐）
- 仓库：`rlaphoenix/nton`（★247），支持 FW 12.0.0+，支持 19.0.1
- 安装：`pip install nton[gui]` 或下载 Windows GUI
- 步骤：
  1. PC 上运行 NTON（GUI 或 CLI）
  2. 选择 NRO 文件：
     - WoPlay: `sdmc:/switch/WoPlay/WoPlay.nro`
     - Dekopon: `sdmc:/switch/dekopon-rf-inputfix.nro`（或官方 v2.2.2）
  3. NTON 自动从 NRO 提取标题信息和图标
  4. 生成 NSP（约 1MB）
  5. 把生成的 NSP 复制到 SD 卡
  6. 在 Switch 上用 DBI → Browse SD Card → 选中 NSP → 安装
  7. 从 HOME 菜单图标启动

### 方案 B：switch-nsp-forwarder（Switch 端）
- 仓库：`TooTallNate/switch-nsp-forwarder`（★144）
- 在 Switch 上直接生成并安装 NSP forwarder，无需 PC
- 需要下载 NRO 到 Switch 后运行

### ⚠️ 风险提示（NTON README 明确）
安装 NRO→NSP forwarder 可能导致主机被 ban（需要 sigpatches 等系统修改）。请用户自行评估风险。

## 验证步骤

1. 从 HOME 菜单图标启动 WoPlay/Dekopon（NSP 标题）
2. WoPlay：不应显示 "cannot run in applet mode" 警告
3. Dekopon：不应显示 "Applet mode: JIT unavailable"
4. 测试按键/触摸是否有反应
5. Dekopon 回传 `sdmc:/switch/dekopon/rf-diag.txt`

## 替代方案（如果不想装 NSP）

用 sphaira 转发器重建，调整选项：
- Svc Debug Mode：Automatic → Permanent
- Profile Selection：勾选
- Screenshot / Video Capture：关闭
- Address Space：Bit36
- Core Mode：保持 3（默认，无 0 选项）

但 NSP 标题与 GBAStation（已知正常）最接近，优先试这个。
