# CI 高频触发核实与整改（2026-12-20）

## 核实结论：存在高频连续触发，但根因是工作流迭代，不是 workflow 自循环

### 数据

- 账户 `dororo42` 的 `dekopon-rf`：41 次 run（后续统计），其中 `rf-p1-tests` 34、`rf-switch-nro` 6、`citra-build` 1。
- 时间分布（按小时）：12-19 11 时 9 次 / 12 时 8 次 / 13 时 5 次 / 14 时 7 次 / 15 时 5 次；12-20 01 时 7 次。**4 小时内 34 次**，最密时 15 分钟内 8 次。
- 失败集中：11 时 7/9 失败、12 时 6/8 失败、15 时 5/5 失败、01 时 7/7 失败。前半段是 stub 迭代的真实编译失败，后半段全是 billing 阻塞（job 未启动）。
- 无 workflow 自循环：所有 `workflow_dispatch` 仅在 workflow 定义；无任何 workflow 内 `git push`/`commit`/`dispatches` 调用。失败是"改 stub → push → 看 CI 失败 → 再改"的人为迭代循环，每次 push 触发 CI。

### 扇出放大（关键）

`p1/**` 分支的每次 push 同时触发 **5 个 workflow**：
- `build.yml`（`branches: ["*"]`）— 12 个并行 job 的完整构建
- `format.yml`（`branches: ["*"]`）
- `libretro.yml`（`branches: ["*"]`）
- `rf-p1-tests.yml`（`p1/**`）
- `rf-switch-nro.yml`（`p1/**`，加进来后）

实际 `format`/`libretro` 未产生 run（可能被上游条件跳过），但 `build.yml` 的 12 job 全构建在 14:24 跑过一次，多个 job 因 runner 磁盘耗尽失败；这与随后 15:02 起的 billing 阻塞相隔约 38 分钟，时间上吻合"高频+重型构建触发账户限制"的用户提醒。

### 与 GH 限制的关系

- 直接阻塞注解是 "recent account payments have failed or your spending limit needs to be increased"——**付款/支出限额**，不是明确的"请求过多"限流。
- 但高频触发（尤其 12-job 全构建）会快速消耗 free 配额并可能触发支出保护；用户收到的"连续触发 CI 且失败"提醒与此一致。
- 结论：高频触发**不是** billing 失败的直接原因（付款状态才是），但确实放大了风险与失败噪音，应整改。

## 已实施整改

| workflow | 改动 | 效果 |
|---|---|---|
| `build.yml` | `push.branches: ["*"]` → `[master, main]` | P1 分支 push 不再触发 12-job 全构建 |
| `format.yml` | 同上 | 不再扇出 |
| `libretro.yml` | 同上 | 不再扇出 |
| `rf-switch-nro.yml` | 移除 `push` 触发，仅 `workflow_dispatch` | NRO 构建只在明确需要时手动触发 |
| `rf-p1-tests.yml` | 保留 push（轻量 gate，约 2 分钟） | P1 分支 push 只跑 1 个轻量 workflow |

**扇出从 5 降到 1**。

## 后续纪律

- 修 stub/调试时先本地 `git diff --check`，确认无语法问题再 push，避免"push 试错"。
- 重型 workflow（NRO、全构建）仅手动触发，且一次只跑一个。
- 账户 billing 修复后先跑一次 `rf-p1-tests` 验证恢复，再 dispatch `rf-switch-nro`。
