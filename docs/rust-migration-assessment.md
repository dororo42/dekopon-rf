# Dekopon 构建语言现状与改用 Rust 的风险收益评估

日期：2026-12-19。范围：Dekopon 基线 `ee6e000a` 的静态统计与工程判断。结论：**不建议整体改用 Rust**；局部新增模块可评估 Rust，但迁移现有核心代码风险收益比极差。

## 1. 当前构建语言与规模

| 语言 | 位置 | 行数 | 说明 |
|---|---|---|---|
| C++20 | `src/`（623 个 `.cpp`、718 个 `.h`） | 232,875 + 90,900 ≈ **323,775** | 主体：video_core 71,782 行、deko3d 后端 7,533 行、core/HLE/audio 等 |
| Kotlin | `src/android/`（151 个 `.kt`） | 26,533 | Android 前端 UI |
| CMake | `CMakeLists.txt` + 各子目录 | 构建系统 | `project(citra LANGUAGES C CXX ASM)`，`CMAKE_CXX_STANDARD 20` |
| Rust | **0 行** | 0 | 仓库内无 `.rs`、无 `Cargo.toml` |

Rust 的角色：仅作为**外部依赖 libuamrt 的构建工具链**——README 要求 `rust-src` + `bindgen`，用于编译 deko3d 的 shader 运行时 `libuamrt`（独立仓库，通过 `git clone` 拉取，输出 `uamrt.dnro` 部署到 SD 卡）。Dekopon 自身代码不含 Rust。

其他关键依赖（均为 C/C++）：Boost、FFmpeg、Qt6、fmt、CryptoPP、cubeb、SDL2、glslang、Sirit、Dynarmic/Oaknut（JIT，子模块未初始化故行数未计入）。

## 2. 改用 Rust 的三种可能范围

| 范围 | 内容 | 可行性 |
|---|---|---|
| A. 整体重写 | 32 万行 C++ → Rust | 不可行（见下） |
| B. 局部替换核心子系统 | 如 video_core（7.2 万行）、JIT 绑定、cache | 极高风险，收益未证 |
| C. 仅新模块用 Rust | 新增独立工具/测试/小组件，通过 FFI 接入 | 可行但收益有限 |

## 3. 风险

1. **规模与耦合**：32 万行 C++ 是经过多年演进的 Azahar/Citra 代码库，与 Boost.icl、Qt、FFmpeg、平台 ABI（switch/libtransistor）深度耦合；不存在机械翻译路径。
2. **JIT/汇编**：Dynarmic 与 Oaknut 是 C++ 模板 + 运行时代码生成，依赖 ARM64 指令编码与宿主 ABI；Rust 生态没有等价的成熟替代，重写等于重新实现 CPU 模拟器核心。
3. **GPU 后端**：deko3d 通过 `libtransistor`/C ABI 调用；NXVK 是 Vulkan C++ 封装。Rust 绑定需维护大量 unsafe FFI，且 Rust 的安全保证在 FFI 边界失效。
4. **性能不确定性**：模拟器热路径（内存读写、JIT、纹理缓存）对数据布局与内联极敏感；Rust 重写可能变慢，且 Switch 上无法快速 A/B 验证（缺实机）。
5. **工程连续性**：当前 P1（Task A/B）已在 C++ 上实现并通过完整编译；改用 Rust 意味着全部重做，且 CI/工具链（devkitPro、容器）需重建。
6. **无证据支撑**：用户目标（P1 split copy、右眼关闭、FrameLiveness 评估）没有一项因 C++ 语言本身受阻；瓶颈假设（GPU copy 回读、重复绘制）与语言无关。

## 4. 收益

- 理论上：内存安全（消除 UAF/越界类 bug）、更好的并发抽象。
- 现实：模拟器主要 bug 是**语义错误**（寄存器状态、GPU 同步、tiled 布局），不是内存安全；Rust 对此无帮助。
- 局部收益：若写新的独立工具（如 trace 分析器、配置校验器），Rust 可带来可维护性，但这类工具用 Python 也能做且成本更低。

## 5. 风险收益比结论

| 维度 | 判断 |
|---|---|
| 编译验证 | P1 已在 C++ 上通过完整编译（docker arm64 948 targets），改用 Rust 需全部重来 |
| 性能收益 | 无证据，且可能负收益 |
| 正确性收益 | 对语义类 bug 无帮助；对内存类 bug 有理论收益但需 FFI 边界之外才成立 |
| 工程成本 | 32 万行 + 全套依赖 + JIT + 两个 GPU 后端，等价于数年项目 |
| 结论 | **风险收益比极差：不建议整体或局部替换现有核心代码** |

## 6. 如果确实要引入 Rust

- 仅限新增独立模块（如测试工具、分析器），用 FFI 边界隔离，不触碰 video_core / JIT / GPU 后端。
- 先在 GH CI 上验证 Rust 工具链与 C++ 链接（cxx/bindgen），确认 devkitPro 交叉编译可行，再决定。
- 任何引入都作为独立立项，不与 P1/P2 混合；初期仅实验分支。

## 7. 一句话

Dekopon 是 C++20（32 万行）+ Kotlin（2.6 万行）项目，Rust 只作为外部 shader 运行时 libuamrt 的构建工具链存在；当前性能/功能目标不受 C++ 语言限制，改用 Rust 是重写整个模拟器而非优化，风险收益比不支持。
