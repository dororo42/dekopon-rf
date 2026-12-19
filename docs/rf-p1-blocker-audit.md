# P1 Task B 前置审计：报告第 15 节 8 项阻塞项

日期：2026-12-19。范围：Dekopon 基线 `ee6e000a` 的静态源码核查。所有引用为本仓库相对路径 + 行号。
结论：8 项全部关闭（4 项可直接进入 Task B，4 项需要代码里显式 guard）。未做实机验证。

## 1. `GetTexCopySurface()` 完整实现

`src/video_core/rasterizer_cache/rasterizer_cache.h:1003-1028`：
- `FindMatch<MatchFlags::TexCopy>(params, ScaleMatch::Ignore)`，只调 `surface.CanTexCopy(params)`。
- 命中后 `ValidateSurface(match_id, params.addr, params.size)`；若 `params.width != params.stride`，构造 `match_subrect`：`width/stride = PixelsInBytes(...)/tiled_size`、`height *= tiled_size`，然后 `rect = match_surface.GetScaledSubRect(match_subrect)`。
- rect 来自 `GetScaledSubRect()` = `GetSubRect() * res_scale`，tiled 分支（`surface_params.cpp:85-92`）为 top-to-bottom：`{x0, height_lod - y0, x0+width, height_lod-(y0+height)}`。
- 为什么 split copy 不命中：`CanTexCopy()`（`surface_params.cpp:39-57`）要求 `FromInterval(copy_interval).GetInterval() == copy_interval`（等价于一个矩形）；tile-row 中间起始 + 整 tile-row 长度的连续区间不是单矩形，因此失败。这正支持 P1 的第二次机会。

**Task B 约束**：split 路径生成的源 rect 必须与上述 top-to-bottom 约定一致；`TrySplitTiledTexCopy()` 已按此实现（strip 的 top > bottom）。

## 2. `ForEachSurfaceInRegion()` 与 `ValidateSurface()`

`rasterizer_cache.h:1033-1068`：
- 按 page 遍历，`Picked` 去重，回调前检查 `surface.Overlaps(addr, size)`；回调后用 `Picked` 标记清除。
- 回调可返回 `bool` 提前 break；无返回则遍历所有重叠 surface。
- 遍历期间**不修改 cache 结构**（不改 slot_surfaces、不 Register/Unregister），只临时置/清 flags；但 `ValidateSurface()` 内的同步上传可能 grow `slot_surfaces`（`rasterizer_cache.h:1195-1210` 注释明确指出），所以 `ValidateSurface` 必须在候选扫描结束后调用，或在调用后重新取得 surface 引用。

`ValidateSurface()`（`rasterizer_cache.h:1178-1251`）：
- 只验证 `invalid_regions & validate_interval`；按 mip level 分段；依次尝试 FindMatch(Copy) → `ValidateByReinterpretation()` → `ValidateByAliasing()` → `FlushRegion()` + `UploadSurface()`。
- res_scale != 1 且 level != 0 时 `runtime.GenerateMipmaps()`。

**Task B 约束**：候选扫描与 ValidateSurface 分两阶段；选中候选后先 `ValidateSurface(candidate, copy_addr, copy_size)`，再重新取 `Surface&`（避免引用失效）。报告 3.5 已要求类似顺序。

## 3. `GetSurfaceSubRect()` 与 `ScaleMatch`

`rasterizer_cache.h:655-700`：
- 先 `FindMatch<SubRect>(params, match_res_scale)`；失败且 `ScaleMatch != Ignore` 时找 Ignore 匹配并创建同尺寸低 scale surface 防止重复尝试。
- tiled 时把 params 的 height/width/stride AlignUp(8) 并 `UpdateParams()`；无匹配则 `width = stride` 后 `GetSurface(...)`。
- 返回 `GetScaledSubRect(params)`（注意用原始 params，不是 aligned_params）。

`ScaleMatch`（`rasterizer_cache_base.h:45-49`）：`Exact` / `Upscale`（只允许更高 scale）/ `Ignore`。`AccelerateTextureCopy()` 当前对 dst 用 `ScaleMatch::Upscale`（`rasterizer_cache.h:308`）。

**Task B 约束**：目标 surface 的 level 必须用 `dst_surface.LevelOf(dst_params.addr)`；若 src/dst res_scale 不同，必须拒绝 fast path 或走 blit 并逐 strip 校验尺寸；不能依赖 `GetSurfaceSubRect()` 的对齐副作用。

## 4. `runtime.CopyTextures()` 两后端语义

- Deko3D（`renderer_deko3d/dk_texture_runtime.cpp:738-758`）：`span<const TextureCopy>`，前置检查 `Image() != nullptr` 且 `!IsCompressed()`；返回 false 表示未执行。同步提交 `dkCmdBufCopyImage` 到 transfer command buffer，`TransferEnd()` 内部处理同步。
- Vulkan（`renderer_vulkan/vk_texture_runtime.cpp:512+`）：`renderpass_cache.EndRendering()`，转换 image 布局（self-copy 用 eGeneral，否则 TransferSrc/DstOptimal），带 pre/post barrier，2 个 copy 在一个 `scheduler.Record` 里提交。
- OpenGL 也存在（`renderer_opengl/gl_texture_runtime.cpp:306+`），用 `glCopyImageSubData`，同样支持多 copy。

`TextureCopy`（`rasterizer_cache/utils.h:38-46`）含 `src_level/dst_level/src_layer/dst_layer/src_offset/dst_offset/extent`，层默认 0（在 `AccelerateTextureCopy()` 未显式填时值初始化为 0）。

**Task B 关键**：两个后端都支持一次调用传入多个 copy（Deko3D 循环、Vulkan transform 到 vk_copies）。这比 RF 的两次调用更安全：应把左右 strip 合并为**一次** `CopyTextures(span{copy_left, copy_right})`，避免"第一条已提交、第二条失败"的部分写入问题。仍需检查 `right_ok/left_ok` 后再提交。

## 5. `CheckFormatsBlittable()`

`pixel_format.cpp:51-70`：按 SurfaceType 判断，Color/Texture 之间、Depth/Depth、DepthStencil/DepthStencil 为 true；其余 false。
`AccelerateTextureCopy()` 当前用它作为 copy 前置（`rasterizer_cache.h:318`），但它语义是 blit 兼容而非严格 copy 兼容。

**Task B 约束**：P1 两条 strip 用 `CopyTextures`（不是 `BlitTextures`），应附加更严格的格式约束：src/dst pixel_format 相同、非 compressed、backend `CopyTextures` 返回 true。`CheckFormatsBlittable()` 只能作为宽松预检，不能替代同格式检查。

## 6. `UpdateParams()` 与 mipmap 规则

`surface_params.cpp:60-77`：levels==1 时 `size = tiled ? BytesInPixels(stride*8*(height/8-1)+width*8) : BytesInPixels(stride*(height-1)+width)`；levels>1 时逐 level `BytesInPixels(level_width*level_height)`；`end = addr+size`。
`CalculateMipLevelOffsets()`（172-186）与 `CalculateSurfaceSize()`（188-201）一致，level_width/height 每级 >>1。
`LevelInterval(level)`（203-208）用 `mipmap_offsets[level+1]` 或 end；`LevelOf(addr)`（210-220）从最高 level 向下找。

**结论**：Dekopon 的 mip offset 规则与 RF `TrySplitTiledTexCopy()` 假设一致；Task A 已使用 `LevelOf()/LevelInterval()/mipmap_offsets[]`，故无需额外改写。RF 的 `TextureByteSize()` 修正（P4）是 frame liveness 用，不属于 P1。

## 7. 测试构建入口

`CMakeLists.txt:146`：`ENABLE_TESTS` 默认 ON（非 iOS）；Switch 构建时强制 OFF（`:237`）。`src/tests/CMakeLists.txt` 注册 `tests` target 并 `catch_discover_tests`。
上游 `.github/workflows/build.yml` 的 Linux job 末尾执行 `ctest -VV -C Release`，但 hosted runner 完整构建两次因磁盘耗尽失败。

**当前状态**：`rf-p1-tests.yml` 用独立最小 target 在 GH 跑 host Catch2（1051 assertions/4 cases 通过）。CMake 测试入口已注册新测试文件，未来完整构建会包含。Switch target 不编译测试，符合预期。

## 8. 返回 false 后的慢路径

`src/video_core/gpu.cpp:903-906`：
```
if (config.is_texture_copy) {
    if (!impl->rasterizer->AccelerateTextureCopy(config)) {
        impl->sw_blitter->TextureCopy(config);
    }
}
```
即 `AccelerateTextureCopy()` 返回 false → `sw_blitter->TextureCopy(config)` 软件复制。

`skip_texture_copy` 设置（`settings.h:596` 默认 false，`config.cpp:369` Switch 设 true）：源 surface 匹配失败且 Fill fallback 失败时返回该设置值。返回 true 表示"跳过复制"（不再走软件 blit），返回 false 才走软件 blit。这与报告修正后描述一致，且是 Switch 有意为之的性能取舍。

**Task B 约束**：split fast path 的任意前置失败必须返回 `Settings::values.skip_texture_copy.GetValue()`（保持原 fallback 语义），不能固定 false；否则会改变 Switch 上 texture copy 的跳过行为。

## Task B 实施清单（据此更新）

1. 在 `AccelerateTextureCopy()` 源匹配失败后、Fill fallback 之前/之后插入候选扫描（报告 3.5 的位置）。
2. 扫描只用 `TrySplitTiledTexCopy()` 判定几何可行性；记录 candidate 的 scale/sample_count/validity/interval 长度，按确定性排序。
3. 选中后先 `ValidateSurface()`，再重新取 `Surface&`。
4. 构造两个 `TextureCopy`（src_level 来自 split.level；dst_level 用 dst surface LevelOf；offset 用 scaled rect 的 left/bottom；extent 用 width/height）。
5. **一次** `runtime.CopyTextures(src, dst, std::array{copy_left, copy_right})`（两后端都支持 span，避免部分提交）；检查返回 true 才记命中。
6. src/dst 同 pixel_format、非 compressed、sample_count 相同、scale 兼容、format blittable 全部先检查。
7. 任一失败 → 返回 `Settings::values.skip_texture_copy.GetValue()`，保留原语义。
8. 加 debug 计数与拒绝原因（可后续提交）。
