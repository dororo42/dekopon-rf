# P1 是否是最终优化项 / 测试包策略（2026-12-19）

## 结论：P1 不是"最终优化项"，是需要实机验证的工程实验

审计报告第 16 节已明确：
- P1 是最值得先做的工程实验，但**不能预先承诺**会让《时之笛 3D》或《姆吉拉的假面 3D》明显提速。
- RF 示例来自 Mario Kart 7 的特定 copy pattern；目标 Zelda 游戏是否命中同类路径，必须先用 instrumentation 证明。
- 若 Zelda 场景根本不触发此类 copy，即使 P1 算法正确，也不会带来可见收益。

因此"优化过的 NRO 测试包"的价值不在于"打了 P1 补丁"，而在于**能回答 P1 是否值得保留**。

## 为什么先加 instrumentation 再构建 NRO

本轮已在 `rasterizer_cache.h` 加了 4 个 `HorizonProfiling::Counter`（复用 Dekopon 既有的 Switch 采样器，无需新框架）：

| 计数器 | 含义 |
|---|---|
| `rf.split_copy.scan` | 普通 source lookup 失败且 gap==0 的次数（进入第二次机会） |
| `rf.split_copy.candidate` | `TrySplitTiledTexCopy()` 返回几何候选的次数 |
| `rf.split_copy.hit` | 两条 strip 成功提交的次数 |
| `rf.split_copy.rejected` | 候选歧义/格式缩放不符/几何不符/后端失败的次数 |

这些计数会进入 `horizon_sampler` 的 counter dump（与 `dk.flushes`、`dk.gpu.*` 等同类），实机采样后可直接判断：
- `scan == 0` → 目标游戏根本不产生这类 copy，P1 对 Zelda 无收益，应停用或回退。
- `candidate > 0 && hit == 0` → 有几何匹配但被保守 guard 拒绝，可针对性放宽（需重新评估风险）。
- `hit > 0` → 快路径确实命中，再对比 FPS/frame time 判断是否有收益。

没有这些计数，测试 NRO 只能"看画面没坏"，无法证明优化有效——这正是报告第 10.3 节要求的"最小 instrumentation"。

## A/B 测试包设计

| 包 | 内容 | 用途 |
|---|---|---|
| 基线 NRO | 上游 v2.2.2 官方版（已下载 `/data/webdav/Dekopon-RF/dekopon-v2.2.2-stable.nro`） | 原版 FPS/画面基线 |
| 优化 NRO（待构建） | 本项目分支 + P1 + instrumentation | 命中计数 + 同场景 FPS/画面对比 |

两者用相同设备/固件/分辨率/游戏场景；先跑基线填 `docs/rf-optimization-baseline.md`，再跑优化包读 counter dump。

## 状态

- instrumentation 已提交 `4faa34e83`，CI 快速 gate 通过（1051 assertions）。
- 完整编译验证：上一轮 docker arm64 948 targets 通过（不含本计数改动，需重跑确认）。
- **优化 NRO 尚未构建**：上游 build.yml 无 Switch job；按 README 需 devkitPro + deko3d-ex + libnx-dlink + libuamrt（Rust/meson）+ 可选 NXVK（podman）。构建必须走 GH Actions。

## 一句话

P1 不是终点而是待验证假设；先让测试包能"证明自己有没有用"，再决定是否保留或转向其他优化（FrameLiveness、P2/P3 等均有评估文档，但都排在 P1 实机数据之后）。
