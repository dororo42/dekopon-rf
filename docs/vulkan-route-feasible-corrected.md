# Vulkan 路线可行性再评估（2026-12-22，修正版）

## 结论修正

之前评估"Vulkan 不可行"是**基于 woplay-azahar-rf 的私有依赖**得出的，不适用于本项目。核实后发现：

**本项目本身就有完整 Vulkan 后端，且 NXVK 驱动公开可用——Vulkan 路线可行。**

## 核实证据

### 1. azahar-rf 与 Vulkan 的关系

- `rfandango/azahar-rf` 有完整 `src/video_core/renderer_vulkan/`，CMake `ENABLE_VULKAN=ON` 默认开启
- 但它**没有 Switch 移植层**（无 `citra_switch/`、无 `nx_create_nro`）——是 PC 项目
- Switch 移植由 `Beliveforever/woplay-azahar-rf` 的 commit `47bea24d` "port Azahar to Switch" 完成
- 所以"azahar-rf 基于 Vulkan"= 它有 Vulkan 渲染器，但不直接产出 NRO

### 2. 本项目（Dekopon）已有 Vulkan 后端

- `src/video_core/renderer_vulkan/` 完整存在（renderer_vulkan.cpp、pica_to_vk.h 等）
- CMake `ENABLE_VULKAN` 默认 ON（`CMakeLists.txt:166`）
- `CMakeLists.txt:260`：`if (OUNCE) set(ENABLE_VULKAN ON ... FORCE)` —— OUNCE/Switch2 构建默认 Vulkan
- 我们的 NRO workflow 显式 `-DENABLE_VULKAN=OFF`（`rf-switch-nro.yml:102`），这是当时为简化构建的选择，不是技术限制
- `externals/nxvk` 是本项目子模块（`.gitmodules:109`），`PalindromicBreadLoaf/nxvk` **公开可用**（580 MB，2026-12-14 更新）

### 3. NXVK 驱动

- `PalindromicBreadLoaf/nxvk` = Mesa NVK Vulkan 驱动移植到 Switch（Tegra X1/GM20B），Mesa 26.2.2
- 提供 `libnvk.a`、`libnvk_support.a`、`pkgconfig/nxvk.pc`
- 构建需 podman/docker：`make image` → `make` → 安装到 devkitPro portlibs
- 也支持 Zink（OpenGL 4.5 over Vulkan）

## 可行方案

### 方案 A：本项目启用 Vulkan（推荐，最贴合用户要求）

1. 在 GH Actions 构建 NXVK：
   - 用容器跑 `nxvk` 的 `make image` + `make`
   - 把 `libnvk.a` / `nxvk.pc` 装到 `$DEVKITPRO/portlibs/switch`
2. 初始化 `externals/nxvk` 子模块
3. workflow 改 `-DENABLE_VULKAN=ON`（去掉 `=OFF`）
4. 保留 `ENABLE_DEKO3D=ON`（CMake 强制 Switch always present），**双后端并存**
5. 构建 `citra_switch_nro`，产物含 Vulkan + Deko3D
6. 实机对比：Vulkan vs Deko3D 的 FPS/画面

**优点**：不改架构、复用现有 P1 优化与 instrumentation、依赖公开、符合 RF 优化路线
**风险**：NXVK 构建耗时（Mesa 全量）、CI 磁盘/时间、Vulkan 后端在 Switch 上的稳定性需实机验证

### 方案 B：直接编译 woplay-azahar-rf 分支（不推荐）

- 缺 `woplay-core-sdk`（404）+ mesa-switch + GBAStationEX
- 即使成功也只是复制现有 1.1.16 NRO，无本项目 P1 改动

## 建议

**执行方案 A**。这是用户要求的 Vulkan 路线，且技术上可行——本项目已有 Vulkan 代码，只需构建 NXVK 依赖并打开开关。

## 前置

- 需解决之前的 u128 编译冲突（ROM 加载修复的日志改动），否则新 NRO 仍无法加载 ROM
- NXVK 构建可能需单独 workflow/缓存，避免与现有 NRO 构建冲突

## 备注

- 之前评估"Vulkan 不可行"针对的是 woplay 私有依赖，本评估修正了这一结论
