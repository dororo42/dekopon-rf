# 本项目作为 GBAStation 3DS 核心的可行性（2026-12-21）

## GBAStation 的核心契约（来自 GBAStation3DSStub.nro 与源码）

1. 核心是独立 NRO，由前端通过 `module.json` 声明（`id`/`name`/`version`/`nro`/`system_dir`）。
2. 前端启动核心时用 argv 传参：ROM 路径、`--return <nro>`（返回前端）、`--log-level`、`--exit-to-main`。
3. 核心直接进游戏（无自有菜单）；游戏结束用 `envSetNextLoad()` 返回前端 NRO。
4. 用户目录 `sdmc:/GBAStation/3ds/`，日志 `sdmc:/GBAStation/3ds/log/`，存档 `sdmc:/GBAStation/saves/3DS/`。

## 本项目（dekopon-rf）现状

- 产物名 `dekopon.nro`，不是 `woplay-azahar-rf.nro` / `GBAStation3DSStub.nro`——可改名，无硬性依赖。
- **已支持 argv[1] ROM 路径**（`citra_switch.cpp:548`），与核心契约一致。
- **无 `--return` / `--exit-to-main` 参数解析**；只有 updater 用 `envSetNextLoad()`（`shell_updater.cpp:342`），无法按前端约定返回。
- 用户目录硬编码默认 `sdmc:/switch/dekopon/`（`config.cpp:39`），与 GBAStation 的 `sdmc:/GBAStation/3ds/` 不同——存档/配置不共享。
- 自带 borealis shell 菜单；作为核心会多一道菜单，除非 argv 传 ROM 路径时跳过。
- 当前源码仍含 Core 0 修复与诊断日志，功能与 GBAStation 3DS stub 同源（都是 Azahar 系）。

## 可行性结论

**技术上可行，但不是即插即用**——需做 3 处小适配：
1. argv 解析：增加 `--return <nro>` / `--exit-to-main` / `--log-level`，游戏结束用 `envSetNextLoad(return_nro)` 返回前端。
2. 用户目录：支持通过 argv 或环境变量指定 user_dir，指向 `sdmc:/GBAStation/3ds/`，共享存档。
3. 提供 `module.json`，声明本项目的 NRO 作为 3DS 核心（id 需区别于现有 azahar-rf）。

**无法直接复用的原因**：GBAStation 现有 3DS 核心是 `woplay-azahar-rf`（带 WoPlay/Vulkan 定制），本项目是 Dekopon（Deko3D 为主）；两者 module.json 的 settings 路径、`AZAHAR_WOPLAY_MODULE` 编译开关不同。

## 建议

- 若目标只是"在 GBAStation 里跑本项目优化"：先做最小适配（argv --return + user_dir 覆盖），成本约 1 天 + GH CI 构建，需实机验证。
- 若目标是"替代 GBAStation 现有 3DS 核心"：还需对齐 settings.json schema、存档目录、宽屏/渲染诊断，工作量大且收益未证（P1 仍是实验）。
- 当前优先级仍应是：等 Core 0 修复版实机验证通过，再决定是否为 GBAStation 适配。
