# Toronja Zelda 性能优化移植可行性（2026-12-21）

## 结论

**部分可借鉴**：Toronja 针对 Zelda"太阳入镜"减速的两个优化中，一个 Dekopon 已天然具备，另一个（小读取窗口）可直接移植；spinlock 优化属于 Switch 2/dynarmic 补丁，不适用。

## 逐项分析

### 1. Scratch 拷贝（commit `2b426330`）—— 不需要

Toronja 代码：
```cpp
#if defined(__SWITCH__) && !defined(__SWITCH2__)
static std::vector<u8> scratch;
scratch.resize(source.size());
std::memcpy(scratch.data(), source.data(), source.size());
source = std::span<u8>{scratch};
#endif
```
原因：Vulkan 驱动的 download 内存是 uncached，逐像素 tile-order 转换一个深度缓冲要 19 ms/帧。

**Dekopon 现状**：deko3d 的 `download_buffer.cpu_cached = true`（`dk_texture_runtime.cpp:374`），`CreateStaging` 用 `DkMemBlockFlags_CpuCached | GpuCached`。即 staging 直接是 CPU cached 内存，**没有这个瓶颈**。不需要移植。

### 2. 小 guest 读取只回读窗口（commit `9e533714`）—— 可移植

Toronja 逻辑：`FlushRegion` 中 `size <= 8` 且无 `flush_surface_id` 时，把回读区间从整个 surface 缩到地址前后 96 KiB；若同帧又在窗口外读，则该 surface 标记为"漫游"，之后恢复整段回读。

**Dekopon 前置条件**：
- `FlushRegion` 对应位置存在（`rasterizer_cache.h:1983` 的 `const auto interval = size <= 8 ? region : region & flush_interval;`）
- 帧计数：Dekopon 无 `frame_counter` 成员，但有 `renderer.GetCurrentFrame()`（`rasterizer_cache.h:175`），可作替代
- 需新增成员：`small_read_frame` / `small_read_surface` / `small_read_wide`（`rasterizer_cache_base.h`）

**风险**：误判"漫游"会漏回读 → 画面错误。Toronja 用 `small_read_wide` 白名单 + 同帧检测规避，逻辑可直接复用。收益需实机验证（Toronja 报告 Switch 1 约 6 ms/帧）。

### 3. dynarmic spinlock（commit `9e533714` 的 patch 部分）—— 不适用

`docker/switch2/patches/dynarmic-spinlock.patch` 针对 Switch 2；Majora's Mask 170k exclusive pairs/帧的优化。Dekopon 的 dynarmic 子模块不同且目标是 Switch 1，不移植。

## 建议

1. **移植项 2（小读取窗口）**：改动小（约 30 行 + 3 个成员 + include），可在 GH CI 通过语法检查与完整编译验证。这是比 P1 split copy 更对症的 Zelda 优化（Toronja 有实机 profiling 证据）。
2. **不移植项 1/3**：Dekopon 已具备等价能力或平台不匹配。
3. **验证门槛**：仍需实机 counter/FPS 数据证明收益；与小读取窗口一起加一个 instrumentation counter（如 `rf.small_read.window/narrow/wide`）便于 A/B 判定。
4. **优先级**：高于当前 P1——因为 Toronja 已证明该路径在 Zelda 上真实存在，而 P1 命中率未证。
