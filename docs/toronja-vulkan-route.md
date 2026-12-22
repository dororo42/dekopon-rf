# Toronja + Vulkan 路线评估（2026-12-22）

## 结论

**用户的想法比"混合两个 NRO"更可行——因为 Toronja 本身就是 Dekopon 续作且已带完整 Vulkan 后端**。不需要把 woplay 后端塞进 Toronja，直接在 Toronja 上启用 Vulkan 即可。

## 核实结果

### 1. 两个 NRO 不能"混合前端/后端"

NRO 是单一可执行文件，前端（`src/citra_switch/`）与后端（`src/video_core/`）**编译链接在一起**，没有运行时接口可以替换。所以"Toronja 前端 + woplay 后端"不能像插件一样拼装。

### 2. 但 Toronja 已经有 Vulkan 后端

- `repos/Olmectron/toronja` CMake：
  - `ENABLE_DEKO3D` 与 `ENABLE_VULKAN` 二选一（`:232-237`）
  - Switch 1：`ENABLE_VULKAN ON`（NXVK）；Switch 2：OunceVK
  - `ENABLE_LSFG` 依赖 Vulkan
- README 明确：Switch 2 用 Vulkan through OunceVK/NVK，Switch 1 也支持 Vulkan
- 有完整 `src/video_core/renderer_vulkan/`（与本项目同源）

### 3. 血缘关系

```
azahar-emu/azahar (PC, Vulkan 渲染器)
├── PalindromicBreadLoaf/dekopon (Switch 移植, Deko3D + Vulkan)
│   └── Olmectron/toronja (Dekopon 续作, Vulkan 主推)
└── rfandango/azahar-rf (PC, RF 优化 + Vulkan)
    └── Beliveforever/woplay-azahar-rf (Switch 移植, Vulkan + WoPlay)
```

Toronja 和 woplay-azahar-rf 是** cousin 关系**（共同祖先 azahar，不同 Switch 移植分支）。Toronja 走 Dekopon→Vulkan，woplay 走 azahar-rf→Vulkan。

### 4. Toronja 已有我们要的优化

- Zelda 太阳场景 depth-buffer read-back 优化（Switch 1：uncached 内存拷贝 + 局部回读）
- Majora's Mask 9→30 fps（dynarmic spinlock）
- shader cache 跨版本保留、pipeline 按需构建
- 见 README "What is different from Dekopon"

## 可行方案（按价值排序）

### 方案 A：直接用 Toronja 作为 Vulkan 路线（推荐）

Toronja 已满足用户的 Vulkan 要求，且：
- 有现成 NRO release（`v0.9.37`，`toronja-switch1.nro`，37.6 MB）
- 已含 Zelda 性能优化（比我们的 P1 split copy 更对症）
- 源码公开、活跃（2026-12-07 最后提交）
- 用户的对照实验：Toronja 在 applet 模式正常

**行动**：直接用 Toronja NRO 做性能测试，不需要"进化"或合并。

### 方案 B：把本项目 P1 改动移植到 Toronja

- 本项目 P1（split copy + instrumentation）在 `rasterizer_cache.h`
- Toronja 基于 Dekopon，`rasterizer_cache.h` 高度同源——**移植难度低**
- 但需要：重新构建 Toronja（需 NXVK 工具链），且 P1 尚未证明有价值
- 顺序：先测 Toronja 原版 → 若 GPU-bound 且 split copy 有机会，再移植 P1

### 方案 C：把 Toronja 的 Zelda 优化移植到本项目

- 之前已评估（toronja-fix-feasibility.md）：小读取窗口（commit 9e533714）可移植
- 与 Vulkan 路线无关，但比 P1 更可能改善 Zelda

## 不建议

- 尝试"前端/后端混合"——架构上不可行（NRO 是单体）
- 编译 woplay-azahar-rf——缺 woplay-core-sdk（404），且只是复制已有 1.1.16 NRO

## 建议下一步

1. 下载 Toronja v0.9.37 NRO 到本机（之前被用户取消，可重试）
2. 用户从 applet 模式或自建 NSP forwarder 测试 Toronja 的 Zelda 性能
3. 若 Toronja 性能明显优于 Dekopon，考虑把 P1 移植到 Toronja 分支

## 备注

用户已成功用第三方 prod.keys + n8.io 生成 NSP，WoPlay 正常启动——同样的流程可用于 Toronja NRO。
