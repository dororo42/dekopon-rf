# GBAStation shell 与路径共享核实（2026-12-20）

## 1. GBAStation 是否有 shell 可参考

**有，且同为 borealis**：
- `beiklive/GBAStation`（3dsstub 分支）主程序用 borealis（`third_party/borealis`），`src/main.cpp` 调用 `brls::Application::init()`，与 Dekopon shell 同框架。
- 关键：GBAStation 的 **3DS 核心 NRO 是 stub**（`GBAStation3DSStub.nro`），由前端**传 ROM 路径直接启动**（`ThreeDSStubMain.cpp` 解析 `argv`，`ThreeDSInput::Init()` 直接 `padConfigureInput`），**没有独立的 borealis shell 菜单**。
- 输入初始化对比：两者 borealis 的 `switch_input.cpp` 关键调用**相同**（`padConfigureInput(GAMEPADS_MAX, NpadStandard)`、`hidSetNpadJoyHoldType`、`hidSetNpadHandheldActivationMode(Single)`）——borealis 输入层不是差异点。
- 因此 GBAStation 的"正常"是**前端菜单（另一个进程）正常 + stub 直接进游戏**，不能证明 Dekopon 的 borealis shell 输入正常。

## 2. Dekopon 能否共享 GBAStation 的文件夹路径与存档

**默认路径不同，但可通过配置对齐**：

| 项 | Dekopon | GBAStation 3DS |
|---|---|---|
| 用户目录 | `sdmc:/switch/dekopon/` | `sdmc:/GBAStation/3ds/` |
| ROM 目录 | `sdmc:/switch/dekopon/roms/` | `sdmc:/GBAStation/3ds/games/`（或前端指定） |
| 存档 | 用户目录下 `sdmc:/switch/dekopon/sdmc/...` | `sdmc:/GBAStation/saves/3DS/` |
| 配置 | `config.ini`（Dekopon 格式） | `config.jsonc` / `azahar.jsonc` |

**结论**：
- 两者都是 Azahar 系的 3DS 模拟器，存档格式（NAND/SDMC 模拟目录结构）理论上兼容，但**目录布局不同**。
- Dekopon 的 `config.ini` 可设置 `roms_dir` / `roms_dir_2` 和 `user_dir`（见 `src/citra_switch/config.cpp:219`），所以可把 ROM 目录指向 `sdmc:/GBAStation/3ds/games/`。
- **存档共享需谨慎**：Dekopon 的 user_dir 下的 `sdmc/`、`nand/` 目录可直接复制自 GBAStation 对应的模拟目录，但两边使用的加密/配置可能不同；建议先备份再试。
- 更简单的方式：用 Dekopon 的 **shell 内"Settings → Paths"** 把 user_dir 指向 GBAStation 目录；但前提是菜单输入可用——这正是当前故障点。

## 3. 综合判断

- GBAStation 正常 vs Dekopon 无反应 → **不是 Atmosphere/手柄/HID 服务问题**（GBAStation 在同一环境正常）。
- 差异在 **Dekopon 必须经 borealis shell 菜单**（GBAStation 3DS stub 直接启动）。
- 官方 v2.2.2 同样症状 → 这是上游 Dekopon 的 shell 输入在该环境下的兼容性问题，不是 P1 改动引入。
- 由于 shell 输入失效，用户无法通过菜单改路径或选游戏；这才表现为"找不到游戏"。

## 4. 可行的下一步（需用户配合）

1. 回传 `dekopon-rf-scan-diag.nro` 生成的 `sdmc:/switch/dekopon/rf-diag.txt`，确认 `ScanGames()` 是否完成、`roms_dir` 是否正确。
2. 若扫描完成但菜单无输入 → 问题确认为 borealis shell 输入；可尝试从 GBAStation 前端"启动外部 NRO/3DS 核心"的功能直接传 ROM 路径给 Dekopon（绕过菜单），因为 Dekopon 的 `main(argc, argv)` 支持 `argv[1]` 作为 ROM 路径。
3. 若要存档共享：先把 GBAStation 的 `sdmc:/GBAStation/3ds/{sdmc,nand}` 复制到 `sdmc:/switch/dekopon/`，备份原目录后再用 Dekopon 测试。
