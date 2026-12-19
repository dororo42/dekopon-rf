# Dekopon 引入 RF FrameLiveness / work-rules 的可行性评估

日期：2026-12-19。结论（基于静态源码核查）：**不建议现阶段整体引入**。右眼关闭 Dekopon 已有等价且默认开启的实现；其余优化（丢弃无人读取的绘制/填充/复制）需要一整套 RF 专有框架，移植量约 270 KB / 16 个文件，且收益在 Tegra X1 上未经证明。

## 1. RF 框架实际做了什么

`FrameLiveness`（`frame_liveness.h` 自述）：记录每个 draw/copy/transfer/fill 读写哪些内存；帧结束时从"上屏内容 + 游戏读回"反向回溯最近两帧，判定哪些工作结果无人消费，从而丢弃：
- 立体模式下未显示的那只眼睛的绘制（含"通过另一只眼睛的 buffer 中转"的情况）；
- 被后续 fill 覆盖的 fill、无人读取的 copy/transfer；
- 由一张图合成整屏的 draw。

由 `WorkRules` 统一投票，配套三个具体规则：`RepeatedEyeRule`、`RepeatedRunRule`、`TwinPassRule`。RF 的 `disable_right_eye_render` 已退役，改由这套框架实现。

## 2. 代码规模与依赖

| 组件 | 文件 | 字节 |
|---|---|---|
| FrameLiveness | `frame_liveness.h` / `.cpp` | 17,128 / 66,968 |
| WorkRules | `work_rules.h` / `.cpp` | 17,501 / 6,815 |
| 规则 | `repeated_eye_rule.*` / `repeated_run_rule.*` / `twin_pass_rule.*` | 21,519 / 18,316 / 30,983（+ 头文件） |
| liveness 支撑 | `liveness/frame_graph.*` / `memory_ranges.*` / `column_use.h` / `trust_policy.h` | 20,190 / 5,149 / 6,134 / 6,979（+ 头文件） |

合计约 270 KB 源码、16 个文件，且依赖 `DrawFacts` 抽象（RF 的 `pica_core` 提供 `MayOverwriteColour/Depth`、`CoversViewport`、`StateHash`、`TextureRows`、`CopiesPixels` 等 10+ 虚函数）。

集成调用点（RF 侧）：`gpu.cpp` 约 15 处（帧末 `EndFrame`、游戏读写 `GameAccess`、其他工作 `OtherWork`、display `NoteDisplay`、settle）、`pica_core.cpp` 2 处（`LeavesOutDraw`）、`rasterizer_cache.h` 2 处（`NoteGuestRead`）。

## 3. Dekopon 现状

- 无任何 `frame_liveness` / `work_rules` / `repeated_*` / `twin_pass` / `liveness/` 文件（前轮审计已确认，本轮复搜确认）。
- 右眼关闭：已有 `RightEyeDisabler`（`src/video_core/right_eye_disabler.cpp`），Switch 预设 `config.cpp:361` 默认 `true`，算法与 RF 旧版一致。**这部分优化已具备，不需要 FrameLiveness。**
- 有 `IsRegionValid()`（surface 级失效区间）但不是帧级依赖图；有 `skip_slow_draw` 设置但与 liveness 无关。
- 有异步 GPU 工作队列（`QueueAsync`/`ProcessSync`），帧边界事件存在（`SwapBuffers`、`EndFrameOnEmulationThread`），这是引入框架的必要钩子，但远不够。

## 4. 为什么不建议现在做

1. **收益未知**：RF 的案例来自 Mario Kart 7 / 立体重复绘制；目标游戏《时之笛 3D》《姆吉拉的假面 3D》是否产生可丢弃工作尚未 instrumentation 证明。P1 split copy 尚且要证明命中率，frames liveness 更甚。
2. **成本高**：需移植 16 个文件 + 在 `pica_core` 实现 `DrawFacts` 抽象（涉及寄存器解析、着色器分析、viewport 覆盖判断），并接入 15+ 个 GPU 钩子。审计报告第 7 节已判断"不是移植而是新建"。
3. **风险大**：误判 liveness 会导致贴图缺失、黑块、错误阴影——与 P1 的纹理错位同类但更难定位（依赖帧间回溯）。RF 自己带 `Verify` 诊断模式说明其误判风险真实存在。
4. **平台差异**：RF 面向 Adreno + 高分辨率 upscaling，丢弃绘制节省的是 GPU work；Deko3D 在 Tegra X1 上的瓶颈是否在此没有数据。

## 5. 建议路径（如果将来要做）

- 前置：先完成 P0 性能采样，确认 GPU-bound 且 frame time 主要耗在重复绘制；用 instrumentation 统计 Stereo 下右眼绘制占比。
- 若右眼是主要浪费：Dekopon 现有 `RightEyeDisabler` 已覆盖，先验证其命中率与逐游戏 allow 表。
- 若确有其他可丢弃工作：走"先纯函数 + 单测，再接单一钩子"的渐进路线，优先实现 `RepeatedEyeRule`（最窄、目标明确）而非整套框架；不要一次引入 `FrameLiveness` + 三个规则 + liveness 子框架。
- 任何引入必须带 debug 开关与逐游戏 allow 表，初期默认 Off。

## 6. 一句话

FrameLiveness/work-rules 是 RF 的高级优化，理论上适用于任何 3DS 模拟器，但对 Dekopon 而言：右眼部分已实现，其余部分投入与风险远超当前证据支撑，应排在 P1 实机验证、性能采样之后，作为独立立项评估。
