# sphaira 转发器排除与剩余排查（2026-12-22）

## 核实结果：sphaira 不是原因

- sphaira（NaGaa95/sphaira，★1082）最新版 `hbl/source/main.c:793`：`__nx_applet_type = AppletType_Application`，与 GBAStation 转发器**相同**。
- 转发器通过 `svcGetInfo(ProgramId)` + `readUserChannel` 获取目标 NRO 路径，机制标准。
- sphaira 转发器默认 `address_space = Bit36`、`core_mode = Three`、`profile_selection = false`。

**结论**：sphaira 转发器本身配置正确，不是输入失效的原因。

## 已排除的假设（汇总）

| 假设 | 排除依据 |
|---|---|
| P1 代码改动 | 官方 v2.2.2 同样无反应 |
| Atmosphere/HID 服务 | GBAStation 前端菜单正常 |
| borealis 框架 | GBAStation 用同款 borealis，输入初始化逐行相同 |
| Core 0 硬绑定 | Toronja 同样绑定且正常 |
| 输入顺序 | 已按 Toronja 顺序修复，用户仍无反应 |
| applet 模式 | 用户已用 sphaira 转发器从 HOME 启动 |
| sphaira 转发器 | 最新版 applet type 正确，机制标准 |
| WoPlay 引导进度保存 | 用户确认所有按键 + 触摸都无反应，不是引导逻辑问题 |

## 剩余可能性

1. **Atmosphere 版本与特定 NRO 的兼容性**：GBAStation 前端正常，但 WoPlay（ImGui+libnx）和 Dekopon（borealis）异常——可能是这两个应用用了某些 Atmosphere 版本变化后受限的 svc/权限（如 JIT、GPU 内存、HID 独占）。
2. **转发器配置差异**：sphaira 创建转发器时有 `ProfileSelection` / `AddressSpace` / `CoreMode` 选项。如果用户为 WoPlay/Dekopon 选了与 GBAStation 不同的配置（例如 profile），可能导致权限/保存数据不同。
3. **固件/ Atmosphere 具体版本**：需要用户提供版本号才能查兼容性。

## 决定性数据点（需用户提供）

1. **Atmosphere 版本 + Switch 固件版本**（System Settings → System → System Update 显示）
2. **sphaira 创建 WoPlay/Dekopon 转发器时的选项**：是否勾选 Profile Selection？Address Space 用什么？Core Mode？
3. **GBAStation 转发器是否也用 sphaira 创建**、选项是否相同？
4. **hbmenu 里其他 homebrew 的按键是否正常**（区分"所有非 GBAStation 应用异常"还是"特定应用异常"）
5. **Dekopon 的 `rf-diag.txt`**：`dekopon-rf-inputfix.nro` 运行后是否有 `ScanGames: complete` 和 controller state 行——若有，说明输入层已到应用，问题在 UI；若只有 "Input initialized"，说明输入事件没到。

**不再盲改代码**。以上任一项数据都能大幅缩小范围。
