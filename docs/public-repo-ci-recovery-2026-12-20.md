# 仓库改 public 与 CI 恢复（2026-12-20）

## 已完成

- `dororo42/dekopon-rf` 已由用户要求改为 **public**（`private: false`）。
- **CI 阻塞解除**：改 public 后 dispatch `rf-p1-tests`（run `50570433174`）→ **success**，1051 assertions / 4 cases。证明之前的 billing 阻塞与私有仓库/付款状态相关，公开仓库恢复了 Actions。
- NRO workflow 的多轮真实构建迭代（每次 dispatch 一次，未高频重试）：
  - `50570628836`：deko3d-ex 失败（缺 `dekodef`）
  - `50572948686`：dekotools 构建成功，libuamrt 失败（meson 1.0.1 < 1.7.0）
  - `50573261785`：meson 升级后失败（Mesa 需 Rust ≥ 1.85 + 缺 libdrm）
  - `50573612071`：Rust 1.100 安装后失败（缺 bindgen）
  - `50573973315`：bindgen 安装后失败（缺 Python mako）
  - `50574426036`：mako 安装后失败（缺 PyYAML）
  - `50580930586`：依赖装齐但 **pkg.devkitpro.org 返回 403**（`dkp-libs.db`/`dkp-linux.db`），Install step 失败
  - `50581050633`：重试一次，同样 403
- workflow 已修复的 YAML 解析错误：`- name: Build dekotools (host: dekodef/dekomme)` 里冒号未加引号导致 GitHub 将整个 workflow 判为 invalid（run 名变成文件路径）；已加引号。

## 当前阻塞：devkitPro 包服务器 403（外部故障）

`pkg.devkitpro.org` 当前对 CI 返回 403（本机 curl 直连也 403）。这是外部服务问题，非代码/配置问题。之前 run 的 Install step 曾成功（说明配置正确），服务器恢复后重试即可。

## 下一步

1. 等 `pkg.devkitpro.org` 恢复（curl 检查 `https://pkg.devkitpro.org/switch/host/x86_64/dkp-libs.db` 返回 200）。
2. 手动 dispatch 一次 `rf-switch-nro`（`workflow_dispatch`）。
3. 若成功，下载 artifact `dekopon-rf-optimized` 到 `/data/webdav/Dekopon-RF/`，验证 NRO 头 + SHA256，更新安装说明。

## 备注

- 仓库已 public，交接文档（handoffs/，非 git 跟踪）仍未上传，符合 skill 纪律。
- 每次构建迭代只 dispatch 一次，遵守降频纪律（扇出已 5→1）。
