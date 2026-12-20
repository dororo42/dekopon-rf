# GBAStation 替代评估（2026-12-20）

## 结论

`https://github.com/beiklive/GBAStation` **不能**替代 `GBAStationEX` 编译 woplay-azahar-rf 分支。两者同源但用途不同，且 woplay 核心还依赖另外两个未公开仓库。

## 核实结果

### beiklive/GBAStation 是什么

- 公开仓库，default `main`，288 MB，描述"基于 borealis 以及各种开源模拟器的现代模拟器前端"，2026-12-13 最后推送。
- 17 个分支，包含 `melonds`、`melonds-opengl`、`standaloneMelonds`、`vulkan_3ds` 等；有 `switchbuild.sh`（输出 `build_switch/GBAStation.nro`）。
- 与 WoPlay 前端确有血缘：之前核查 WoPlay.nro 的 CIA 安装布局代码注明改编自 `tico-dekopon`（同类生态）；GBAStation 的 `GameInputManager.cpp` 中出现 `woplay` 字样（代码搜索 1 处）。
- 它是**独立的前端模拟器项目**（mGBA/melonDS/NDS 等 core），不是 WoPlay 菜单前端的 native 构建产物。

### 关键缺失（决定性证据）

1. 全 GitHub 代码搜索 `woplay_vulkan_menu_bundle` = **0 结果**。GBAStation 的 `CMakeLists.txt`（main / vulkan_3ds / dev 分支）均无该 target；`switchbuild.sh` 只构建 `GBAStation.nro`。
2. `build-switch.sh` 要求 `../GBAStationEX/build/native-switch` 作为 `WOPLAY_NATIVE_BUILD`，并先执行 `cmake --build "$sdk" --target woplay_vulkan_menu_bundle`——该确切目录/target 在 GBAStation 中不存在。
3. `woplay_cast.cmake` 还要求 `../woplay_melonDS` 及其 `build_core11_switch/`（含 `libdatachannel-static.a`、DTLS mbedTLS 等）：`beiklive/woplay_melonDS` 404，GitHub 搜索 0 结果。GBAStation 各分支均无 `build_core11_switch` / `cast-switch-deps` 相关产物。

### 因此

woplay 分支的 NRO 构建需要至少三个外部依赖，其中两个（GBAStationEX 的 native-switch bundle、woplay_melonDS 的 cast 依赖）无法通过 beiklive/GBAStation 获得。仅当满足下列条件之一才可能继续：
- 用户提供 GBAStationEX / woplay_melonDS / mesa-switch 的仓库地址或压缩包；或
- 提供已构建好的 `native-switch` 与 `build_core11_switch` 目录；或
- 放弃 `AZAHAR_WOPLAY_MODULE=ON`，用 `-DAZAHAR_WOPLAY_MODULE=OFF` 构建不带 WoPlay 菜单的 azahar-rf NRO（需验证该分支是否支持此开关且产物可用）。

## 状态

- woplay-azahar-rf 已作为分支导入 `dororo42/dekopon-rf`（完整历史，HEAD `81332f14`）。
- 主线 P1 NRO 已成功构建（`/data/webdav/Dekopon-RF/dekopon-rf-optimized.nro`），不受本评估影响。
- 所有编译仍走 GH Actions，本机未编译。
