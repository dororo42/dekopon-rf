# 从 Beliveforever/woplay-azahar-rf 吸收优化的评估

日期：2026-12-19。对象：`Beliveforever/woplay-azahar-rf`（`rfandango/azahar-rf` 的 fork，9 ahead / 33 behind 上游），与 Dekopon 同为 Switch 平台 3DS 模拟器，但渲染后端、前端、工作规则框架不同。

结论：可吸收项有限。已吸收 1 项（Switch SD 存档预分配）；其余多为 RF 专有框架或 Vulkan+N Mesa 特定，不能直接移植。

## 已吸收

| 项 | 来源 commit | 改动 | 状态 |
|---|---|---|---|
| Switch SD 存档预分配 | `d9f1bc6c` / 1.1.4 | `SaveDataArchive::CreateFile` 在 `__SWITCH__` 下先 `Resize+Flush` 再写，避免 FAT/exFAT 拒绝 seek past EOF | 已提交 `066460a0`，待 GH CI 验证 |

## 不适合直接吸收（附理由）

| 项 | 来源 | 理由 |
|---|---|---|
| Switch vertex precision 自动档位（`switch_vertex_precision.h`） | `7ed5d89b` | 修改点位于 `spv_fs_shader_gen`/`spv_vs_shader_gen`（Vulkan SPIR-V 路径）和 `RF_RENDER_DIAGNOSTIC` 标志；Dekopon 主后端是 Deko3D，语义需重做 |
| `RFDiag` 渲染诊断开关 | `7ed5d89b` | 依赖 RF 的 `work_rules`/`frame_liveness`/`list_repeat` 框架；Dekopon 无对应实现（审计已确认） |
| Work rules（RepeatedEyeRule / RepeatedRunRule / TwinPassRule） | `7ed5d89b` 等 | Dekopon 无同框架，引入等于新建子系统，风险高 |
| Savestate 流式压缩 + 校验（`switch_state_stream`） | `ba7d99ec` | 需要 `SupportsSaveStates()` loader 钩子、state revision 固定、zstd 流式写入，改动跨 savestate/loader/compression；Dekopon 现有 zstd 直接压缩可用，收益主要是内存峰值，需单独立项 |
| Shader cache 中断恢复（`switch_cache_recovery.h`） | `ba7d99ec` | Vulkan pipeline/shader disk cache 特定，Dekopon 的 NXVK 后端结构不同，不能照搬 |
| SaveData 格式化中断恢复 | `d9f1bc6c` | 与 SD 存档预分配同族，但改动涉及 `ArchiveSource_SDSaveData::Format` 的备份/恢复语义，需实机验证格式中断场景后再定 |
| Dynarmic/Oaknut 自定义 fork | `c533d174` / `2512d105` | 是外部子模块指针，非本项目 patch；若要吸收需评估 fork 改动内容，超出源码范围 |
| CIA/存档路径适配 | `47bea24d` | 其 Switch 文件 I/O 适配基于 tico-dekopon，Dekopon 已有原生 Switch 文件系统路径，重复 |

注：`woplay-azahar-rf` 的 README 仍标注 "Adreno only"，但仓库内已有完整 Switch 移植（CMake target `citra_switch_nro`、`gbastation/module.json` 声明 `woplay-azahar-rf.nro`）。其发布产物未上 GitHub，依赖私有/独立维护的兄弟仓库（GBAStationEX、mesa-switch SDK），因此不能作为现成核心二进制来源，只能作为源码参考。
