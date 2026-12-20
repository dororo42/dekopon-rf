# NRO 构建恢复检查（2026-12-20）

## 结论：GitHub 计费阻塞仍在，无法推进

2026-12-20 复查：
- 重新 dispatch `rf-switch-nro`（run `50564624562`）→ 失败，注解仍为 "recent account payments have failed or your spending limit needs to be increased"。
- 用轻量 `rf-p1-tests` 复核（run `50564684606`）→ 同样失败，同样注解。证明是**账户级**阻塞，非 workflow 或构建问题。
- 账户 `dororo42` 为 free plan；无其他可用 GitHub 账户或组织（gh auth status 仅一个账号，user/orgs 为空）。
- 本机无 devkitPro（`/opt/devkitpro` 不存在，无 `aarch64-none-elf-gcc`）；按用户纪律本机也不得编译，故无本地替代路径。

## 需要用户操作（唯一解除方式）

1. 打开 https://github.com/settings/billing （Settings → Billing & plans）。
2. 修复付款方式 / 提高 spending limit / 清理欠费。
3. 验证：任一 workflow 能启动（不再出现该注解）。
4. 告诉我，我重跑：
   `gh api -X POST repos/dororo42/dekopon-rf/actions/workflows/rf-switch-nro.yml/dispatches -f ref=p1/split-copy-algorithm`

## 阻塞期间可做的事（已全部完成）

- P1 算法 + cache 集成 + instrumentation：代码完成，CI 曾通过快速 gate（1051 assertions）与完整编译（docker arm64 948 targets）。
- 官方基线 NRO（v2.2.2 / v3.0.0-RC1）+ hpak 已下载到 `/data/webdav/Dekopon-RF/`，安装说明已写。
- 所有评估文档（FrameLiveness、Rust、woplay 吸收、P1 价值门槛）已提交。

## 无法在阻塞期间做的事

- 构建含 P1 改动的优化 NRO（需 GH Actions）。
- 任何 GH 上的编译、测试、artifact 产出。
