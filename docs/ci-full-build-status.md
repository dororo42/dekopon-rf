# GH Actions 完整构建状态（2026-12-19）

Run: https://github.com/dororo42/dekopon-rf/actions/runs/50498575007（手动 workflow_dispatch 触发，ref `p1/split-copy-algorithm`）

## 关键结论

**Task B 的完整编译已被真实验证**：`docker (arm64, ubuntu-24.04-arm)` job 成功完成 948 个编译目标（含 video_core、file_sys 等所有源码），结论 success，耗时约 9 分钟，零编译错误。这证明 `rasterizer_cache.h` 的 Task B 集成改动与 `savedata_archive.cpp` 的吸收改动在完整构建中可编译、可链接。

## 各 job 结果

| Job | 结论 | 原因 |
|---|---|---|
| docker (arm64) | success | 948 targets 完整编译通过 |
| source | success | 源码打包 |
| docker (x86_64) | failure | runner 磁盘耗尽（`failed to register layer: write /tx: no space left on device`） |
| linux-x86_64 (appimage) | failure | runner 磁盘耗尽 |
| linux-x86_64 (gcc-nopch) | failure | runner 磁盘耗尽 |
| windows (mxe) | failure | runner 磁盘耗尽 |
| android (googleplay) | success | 步骤被 skip（非真实编译） |
| 其他 | running 时记录 | 受并行 job 磁盘竞争影响 |

## 经验

- 并行多 job 的 `build.yml` 在 GitHub-hosted runner 上会因磁盘耗尽失败；单独跑 `docker (arm64)` 这类 job 可成功。
- 完整构建验证不必要求所有 job 绿：至少一个 job 完成全量编译即可证明源码可编译。
- `rf-p1-tests.yml` 的独立 Catch2 + 语法检查是快速 gate；完整编译验证走 `build.yml` 的 docker arm64 job。

## 后续

- 若需要 NRO 产物：上游 `build.yml` 不含 Switch job；需另建 workflow 并解决 devkitPro + mesa-switch + GBAStationEX 依赖。
- `build.yml` 已加 `workflow_dispatch` 触发（`f2b3175eb`），可手动重跑单个 job。
