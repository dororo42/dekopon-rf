# GitHub Actions 配额审计与缓存清理（2026-12-20）

## 核实结果：账户级 CI 数量

- 账户 `dororo42`：free plan，60 个 public repo + 10 个 private repo。
- `dekopon-rf` 仓库：10 个 workflow，共 39 次 run（13 success / 26 failure）：`rf-p1-tests` 33 次、`rf-switch-nro` 5 次、`citra-build` 1 次。大量 failure 来自早期的 stub 迭代与后来的计费阻塞。
- REST API 无 billing/usage 端点（`user/billing` 404）；token scope 无 `billing`。无法直接读分钟配额，但 job 注解明确是 "payments have failed or spending limit needs to be increased"。

## 发现与清理

| 项 | 清理前 | 清理后 | 动作 |
|---|---|---|---|
| `dekopon-rf` artifacts | 2（source + docker-arm64，来自失败的全构建 run） | 0 | 已删除（本项目过时产物） |
| `dekopon-rf` caches | 0 | 0 | 无 |
| `HyDoLink` caches | 18 个 / 9.58 GB | 4 个 / 1.51 GB | 经用户授权，删除 12-07/12-08 的 14 个，保留 12-10 的 4 个 |
| `remote-cli` caches | 1 / 0.54 MB | 不变 | 太小，未动 |
| `chanlun-tdx` caches | 3 / 22.69 MB | 不变 | 太小，未动 |

全账户缓存从约 9.6 GB 降到约 1.53 GB，远低于 GitHub free 的 10 GB 上限。

## 结论

- 缓存占用**不是**当前 Actions 阻塞的原因（注解明确是付款/支出限额，不是配额超限）；但清理后配额余量充足，消除潜在隐患。
- 计费阻塞仍需用户在 GitHub Settings → Billing & plans 修复付款方式/限额，才能恢复 GH Actions。
- 其它仓库的 artifacts（HyDoLink 89、Breeze 81、remote-cli 37 等）未动——属其它项目，需单独授权。

## 环境备注

- 局域网代理 `192.168.2.153:16491/16492` 已不可达；环境变量 `http_proxy=http://127.0.0.1:10800` 也无法用于 github.com。
- **直连可用**：`git push` 与 `gh api` 均无需代理（已验证推送 `50af959db` 成功）。后续不再依赖代理。
