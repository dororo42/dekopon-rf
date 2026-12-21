# Switch 平台 3DS 模拟器/核心项目生态评估

日期：2026-12-21。数据来源：GitHub Search/REST API 实时查询（stars、created_at、pushed_at、`stats/participation` 52 周提交分布）。评分口径见文末。

## 1. 核心项目排名（按综合评估）

| 项目 | ★ | Fork | 创建 | 最近推送 | 近12周提交 | 近4周提交 | 定位 |
|---|---:|---:|---|---|---:|---:|---|
| **azahar-emu/azahar** | 9021 | 998 | 2024-03 | 2026-12-17 | 193 | 72 | 上游 PC 3DS 模拟器（非 Switch） |
| **rfandango/azahar-rf** | 414 | 27 | 2026-11-23 | 2026-12-20 | 343 | 208 | RF 性能分支（PC + Switch 源，非独立 NRO 产物） |
| **PalindromicBreadLoaf/dekopon** | 173 | 12 | 2026-06-26 | 2026-12-17 | 238 | 117 | **本项目基线**，Azahar 的 Switch 移植 |
| **Raibatsu/raikopon** | 70 | 4 | 2026-07-18 | 2026-09-13 | 0 | 0 | Dekopon fork，已停更 3 个月 |
| **Olmectron/toronja** | 15 | 0 | 2026-11-18 | 2026-12-16 | 156 | 4 | **Dekopon 活跃续作**，支持 Switch 2 + Toronja Link |
| **Beliveforever/woplay-azahar-rf** | 1 | 0 | 2026-12-10 | 2026-12-21 | 299 | 164 | WoPlay 生态 3DS 核心（owner fork，1.1.15） |

其他相关但非同类：jojodogm-ctrl/emufii（★1108，多人联机工具）、premohq/PlayTendoh（★572，PS5 homebrew 模拟器）、AquariusYT/3DSwitchEMU（★1，2019 归档级）等，均非 Switch 3DS 模拟器核心。

## 2. 血缘关系（同一 Azahar/Citra 家族）

```
azahar-emu/azahar (★9021, 上游)
├── PalindromicBreadLoaf/dekopon (★173, Switch 移植)
│   ├── Raibatsu/raikopon (★70, 停更)
│   └── Olmectron/toronja (★15, 活跃续作, Switch 2)
└── rfandango/azahar-rf (★414, 性能分支)
    └── Beliveforever/woplay-azahar-rf (★1, WoPlay 核心)
```

本项目 `dororo42/dekopon-rf` 基于 Dekopon，位于 `dekopon → 本项目` 分支。

## 3. 逐项评估

### 3.1 Olmectron/toronja —— 最值得关注（★15 但技术价值高）

- **血缘**：README 明确 "continuation of Dekopon"，即本项目基线的直系续作。
- **活跃度**：近 12 周 156 提交；近 4 周仅 4（最近一次推送 12-16，12-07 发布 transfer-v1.2.0）——说明近期在做 Switch 2 移植，节奏放缓但仍在推进。
- **关键优化（与用户目标 Zelda 直接相关）**：
  - Majora's Mask 3D Sheikah Stone 列表 9 fps → 30 fps（dynarmic spinlock 的 `std::call_once` 优化）
  - **Zelda 游戏中"太阳入镜"减速**：每帧 depth-buffer read-back → Switch 2 用 host-imported download memory；Switch 1 用 uncached 驱动内存拷贝 + 只回读游戏实际读取的区域
  - Switch 1 管线等待优化、着色器缓存跨版本保留
- **有可用 NRO**：release `v0.9.37` 含 `toronja-switch1.nro`（Switch 1），`transfer-v1.2.0` 也有 Switch 1 NRO。
- **结论**：这是**现成的、经过实机 profiling 的 Dekopon 后继**，其 Zelda 优化比我们正在做的 P1 split copy 更对症（P1 尚未证明命中率）。

### 3.2 rfandango/azahar-rf —— 性能思想来源（★414，最活跃）

- 近 12 周 343 提交、近 4 周 208，是生态中活跃度最高的分支。
- FrameLiveness/work-rules、split copy、右眼关闭等优化都来自这里。
- 但它的优化依赖自研框架（Dekopon 无），且**无独立 NRO 产物**；WoPlay 核心是它的 Switch 移植版。

### 3.3 PalindromicBreadLoaf/dekopon —— 本项目基线（★173）

- 近 12 周 238、近 4 周 117，健康活跃。7 个 open issue。
- 无 Switch NRO release（上游只发 NRO？本轮检索显示 release 列表存在但我们的项目已本地下载过 v2.2.2/v3.0.0-RC1）。

### 3.4 Raibatsu/raikopon —— 已停更（★70）

- 近 12 周 0 提交，最后推送 2026-09-13，6 个 open issue。不建议作为参考。

### 3.5 Beliveforever/woplay-azahar-rf —— WoPlay 核心源（★1）

- 近 12 周 299 提交（几乎全部在 12-10 后），是 WoPlay 1.1.15 的开发者 fork。
- 依赖未公开的 GBAStationEX / mesa-switch，无法独立编译；本项目已完整克隆为分支。

## 4. 评分口径

综合分 = 星级(30%) + 近12周提交(40%) + 数据新鲜度(20%) + 产物可用性(10%)。归一化后：
- Toronja 因 Zelda 针对性优化 + 有 NRO 产物，尽管 ★低，实际可借鉴价值最高。
- azahar-rf 因活跃度与思想来源排第二。
- dekopon 作为基线排第三。

## 5. 对项目下一步的建议

1. **短期**：Toronja 的 Zelda depth-buffer read-back 优化值得单独移植评估（比 P1 更对症），但其 Switch 2 部分依赖 kaiHEN/ounce-devkit，Switch 1 部分（uncached 驱动内存拷贝 + 局部回读）可能可迁移到 Dekopon 的 Deko3D 后端。
2. **对比测试**：下载 `toronja-switch1.nro` 作为性能对照基线，与官方 v2.2.2 和本项目 `dekopon-rf-corefix.nro` 做 A/B。
3. **不建议**：切换到 raikopon（停更）或直接转为 woplay-azahar-rf（依赖封闭）。
4. **P1 定位不变**：仍是实验，需 counter dump 证明命中；Toronja 提供了更直接的 Zelda 优化路径。
