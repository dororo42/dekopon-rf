# 优化 NRO 实机问题修复报告（2026-12-20）

## 用户反馈

1. 优化 NRO 可启动，但无法加载 ROM 游戏
2. 进入程序后左 Joy-Con 断联（已排除手柄硬件问题）

## Bug 1：ROM 加载失败 —— 已定位并修复

**根因**：Task B（commit `8ca352b74`）在 `AccelerateTextureCopy()` 中把基线 4 处 `return false` 错误地改成了 `return Settings::values.skip_texture_copy.GetValue()`：
- `output_gap != 0` 参数不匹配
- 目标 surface 找不到（`!dst_surface_id`）
- 格式不兼容（`dst_surface.type == Texture || !CheckFormatsBlittable`）
- 源/目标宽度不匹配

Switch 上 `skip_texture_copy` 默认 `true`（`src/citra_switch/config.cpp:361`），导致这些原本应返回 `false` 走软件 blit（`sw_blitter->TextureCopy()`，`gpu.cpp:903-906`）的路径被跳过 → 纹理复制失效 → ROM 游戏无法加载。

另外把正常路径的 `runtime.CopyTextures()`（基线为 fire-and-forget）改成检查返回值并 skip，也偏离基线。

**修复**（commit `e02b04153`）：
- 上述 4 处恢复 `return false`
- 正常路径 `CopyTextures()` 恢复 fire-and-forget
- 保留 split fast path 自身 guard 的 `skip_texture_copy` 语义（审计文档第 8 项要求）
- 修复后 P1 测试全绿（run `50614411588`，1051 assertions/4 cases），证明算法本身未回归

## Bug 2：左 Joy-Con 断联 —— 非本次改动引入，已加诊断日志

**核实**：`git diff ee6e000a..HEAD` 确认源码改动只有 rasterizer/surface_params/savedata_archive/CI/docs，**未触及任何 HID/输入代码**。上游 Dekopon 与 azahar 均无相关 issue/PR（搜索 `joycon`/`disconnect`/`controller` 结果里唯一相关的是未合并的 PR #6 gyro source，非断联）。

**诊断日志**（commit `7ec52836c`，写入 `sdmc:/switch/dekopon/rf-diag.txt`）：
- 输入初始化、ROM 启动/退出
- controller `style_set` 与左/右连接状态**变化**（只在变化时记录，避免刷屏）
- `emulation.cpp` 标准日志补充 `Core::System::Load` 开始/结果、program_id（`sdmc:/switch/dekopon/log/azahar_log.txt`）

**技术坑**：最初在 `citra_switch.cpp` 用 `LOG_INFO` 引入 `common/logging/log.h` → `common_types.h` 的 `u128` 与 libnx `<switch.h>` 的 `u128` typedef 冲突，导致 NRO 编译失败；改用不引入该头文件的 `FILE*` 直写方案解决。

## 验证与交付

- NRO 构建 run `50617922371`（github.com/dororo42/dekopon-rf）success
- 新 NRO：`/data/webdav/Dekopon-RF/dekopon-rf-optimized.nro`，24,617,516 bytes，SHA256 `d2fbaaa5f72f988f5d9c28541073b5cdf256f89f870edb70913d8b2316dfa1fd`，NRO0 头验证通过
- 诊断字符串已在二进制中确认存在
- 安装说明已更新（新哈希 + 日志路径）

## 待用户配合

1. 用修复版 NRO 测试 ROM 是否可加载
2. 回传 `sdmc:/switch/dekopon/rf-diag.txt` 与 `sdmc:/switch/dekopon/log/azahar_log.txt` 以定位 Joy-Con 断联
3. 若断联仍在，对比官方 v2.2.2 是否同样断联（区分构建差异 vs 固件/环境问题）
