# woplay-azahar-rf 作为独立分支（2026-12-20）

## 已完成

- 完整克隆 `https://github.com/Beliveforever/woplay-azahar-rf.git` 到 `/home/doro/Dekopon-RF/woplay-azahar-rf`（**完整历史**：11,495 commits，93 MB .git，HEAD `81332f14` "perf: limit looping PCM16 refreshes in Azahar-RF 1.1.14"）。WoPlay 前端引用的 baseline SHA `b36570a5...` 在历史中存在。
- 推送为 `dororo42/dekopon-rf` 的独立分支 `woplay-azahar-rf`（远端 HEAD `81332f14`）。使用代理 `16492`。
- 分支隔离验证：P1 主线 `p1/split-copy-algorithm` HEAD 未变（`0ad316f2`）；仓库现有 3 个分支：`main`、`p1/split-copy-algorithm`、`woplay-azahar-rf`。

## 仍不可编译该分支 NRO

- `gbastation/build-switch.sh` 依赖 `../GBAStationEX/build/native-switch`（`woplay_vulkan_menu_bundle`）与 `../mesa-switch/mesa-unified-install-26.3.1/...`（libvulkan.a）。两个兄弟仓库均未公开（`Beliveforever/GBAStationEX`、`Beliveforever/mesa-switch` 均 404）。
- 该分支 CMake target 为 `citra_switch_nro`，`AZAHAR_SWITCH_NRO=woplay-azahar-rf`（`AZAHAR_WOPLAY_MODULE=ON` 时），产物名与 WoPlay 前端期望一致。
- 若要编译，需用户提供 GBAStationEX 与 mesa-switch 的仓库/压缩包，并为该分支单独建 workflow。当前 `rf-switch-nro.yml` 属于 Dekopon 主线，不适配 woplay 分支。

## 备注

- 本仓库已 public（2026-12-20）；分支并存不影响主线 CI（分支触发条件已降频：`rf-p1-tests` 仅 p1/**，`rf-switch-nro` 仅手动）。
- 所有编译仍走 GH Actions，本机未编译。
