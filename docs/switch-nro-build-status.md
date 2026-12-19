# Switch NRO 构建 workflow 状态（2026-12-19）

## 已建立

`.github/workflows/rf-switch-nro.yml`（提交 `4b14acf97`）：
- 触发：`workflow_dispatch` + push 到 `p1/**`
- 容器：`devkitpro/devkita64:latest`
- 步骤：装 Switch portlibs（freetype/bzip2/png/zlib/curl/libexpat）+ 系统工具（cmake/ninja/meson/glslang/rustc/cargo）；clone deko3d-ex、libnx-dlink、libuamrt 为兄弟目录；make 构建 deko3d-ex/libnx-dlink；meson 构建 libuamrt（host tool + dnro host sources，含 Rust sysroot）；cmake 配置 Dekopon（`-DENABLE_VULKAN=OFF`，跳过 NXVK）；build target `citra_switch_nro`；上传 artifact `dekopon-rf-optimized`。

## 阻塞：GitHub 账户级计费问题

首次触发 run `50502828643` 失败，注解：
> The job was not started because recent account payments have failed or your spending limit needs to be increased. Please check the 'Billing & plans' section in your settings

核实为**账户级**（非 workflow 问题）：同期 `rf-p1-tests` 的 run `50502828518`、`50502320236` 也因同样原因失败。账户 `dororo42` 为 free plan，但 GitHub 报告付款失败/支出限额。

**需用户处理**：GitHub Settings → Billing & plans，修复付款方式或提高 spending limit；之后重跑 workflow 即可（`gh api -X POST repos/dororo42/dekopon-rf/actions/workflows/rf-switch-nro.yml/dispatches -f ref=p1/split-copy-algorithm`，或再 push 一次）。

## 构建成功后的后续

1. 从 run 下载 artifact `dekopon-rf-optimized`，解压得 `dekopon.nro`。
2. 复制到 `/data/webdav/Dekopon-RF/dekopon-rf-optimized.nro`，验证 NRO 头 + SHA256。
3. 更新 `安装说明.md`，加入优化包条目。
4. 实机：先跑官方 v2.2.2 基线，再跑优化包；读 counter dump（`rf.split_copy.scan/candidate/hit/rejected`）按 `docs/p1-value-gate.md` 判定 P1 去留。
