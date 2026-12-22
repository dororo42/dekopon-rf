# Vulkan 路线可行性评估（2026-12-22）

## 结论

**技术上可参考，但现阶段不可行**——核心依赖 `woplay-core-sdk` 未公开（404），且 Vulkan 与本项目 Deko3D 是不同技术路线。

## 核实结果

### 1.1.16 NRO 的技术栈（从二进制确认）

`/data/webdav/woplay-azahar-rf.nro`（44,508,781 bytes，SHA 50d8ee92）：
- 版本 **1.1.16**（源码仓库 `CMakeLists.txt:2` 确认为 1.1.16）
- **Vulkan 后端**：`Azahar-RF Switch Vulkan depth capture`、`Citra Vulkan`、`CPU JIT`
- WoPlay 集成：`ApplyWoPlayOptions`、`CN=WoPlay Mic`、`woplay-voice-history`、WebRTC Viewer

### 构建要求（源码确认）

`src/citra_switch/CMakeLists.txt`：
- `option(AZAHAR_WOPLAY_MODULE ... OFF)`
- `if (AZAHAR_WOPLAY_MODULE) if (NOT ENABLE_VULKAN) message(FATAL_ERROR "The Azahar-RF WoPlay module requires Vulkan")`
- 链接 `nxvk vulkan-headers tsl::robin_map`
- `MESA_SWITCH_VULKAN` 指向 mesa 的 `libvulkan.a`

`gbastation/build-switch.sh`：
- `-DAZAHAR_WOPLAY_MODULE=ON -DMESA_SWITCH_VULKAN=$vulkan -DCMAKE_PREFIX_PATH=$mesa`
- 构建 `woplay_vulkan_menu_bundle` target

### 关键阻塞：依赖未公开

- `.gitmodules` 中 `woplay-sdk` → `https://github.com/Beliveforever/woplay-core-sdk.git`
- **该仓库 404（不存在/私有）**——这正是之前缺失 GBAStationEX 的替代，但仍不可得
- 本地 clone 的 woplay 分支无 `woplay-sdk` 目录（子模块未初始化）
- mesa-switch（`libvulkan.a`）同样缺失（之前核实）

### 与本项目路线的差异

| 维度 | 本项目（Dekopon/P1） | woplay-azahar-rf 1.1.16 |
|---|---|---|
| 渲染后端 | Deko3D（`-DENABLE_VULKAN=OFF`） | Vulkan（NXVK/Mesa） |
| 菜单 | borealis | WoPlay native Vulkan menu |
| P1 split copy | 已实现 | 未确认（RF 分支可能有自己的优化） |
| 依赖 | deko3d-ex/libuamrt（已解决） | woplay-core-sdk + mesa-switch（均缺失） |
| 可编译性 | 已构建成功 NRO | 不可编译（缺依赖） |

## 参考价值的边界

可以借鉴的**思想**（不需要依赖）：
1. 右眼关闭从 `RightEyeDisabler` 迁到 `FrameLiveness`（已评估，见 frameliveness-feasibility.md，不建议移植）
2. Zelda depth-buffer read-back 优化（小读取窗口，可移植，见 toronja-fix-feasibility.md）
3. Vulkan 渲染诊断框架（RF_RENDER_DIAG，需 Vulkan，不适用）

不可借鉴的部分（需完整依赖）：
- WoPlay menu、WebRTC 语音、cast transport、Slang shader preset——全部依赖 woplay-core-sdk

## 建议

1. **不切换到 Vulkan 路线**：缺 woplay-core-sdk + mesa-switch，无法编译；且本项目 P1 验证尚未完成
2. **只吸收可移植的 Zelda 优化**：`9e533714` 小读取窗口（不依赖 Vulkan），比 P1 更对症
3. **若将来要 Vulkan**：需用户提供 woplay-core-sdk 与 mesa-switch 仓库/压缩包，并新建 workflow；届时本项目需整体改用 NXVK 工具链，工作量大

## 状态

- 用户已用第三方 prod.keys + n8.io 生成 NSP，WoPlay 1.3.x 正常启动 → 前端问题已解决
- 本项目主线 P1 NRO 仍需完成 u128 编译错误修复（ROM 加载 bug 的修复版）
