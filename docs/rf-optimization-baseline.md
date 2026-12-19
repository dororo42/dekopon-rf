# Dekopon-RF optimization baseline (P0)

Status: initialized 2026-12-19. This file records the reproducible source/build
baseline for the RF-inspired P1 split tiled texture copy work. Fill in the
Switch-specific fields from real-device tests; do not guess them.

## Source baseline

- Upstream: https://github.com/PalindromicBreadLoaf/dekopon
- Audit baseline SHA: `ee6e000a7f2efe3c6e088c5eadebcbefea44fc0f`
- CI repository (private): https://github.com/dororo42/dekopon-rf
- P1 branch: `p1/split-copy-algorithm`
- RF algorithm reference: `rfandango/azahar-rf@7fc69a166df3f5602151cd20d9e7814988c059f8`
- RF PICA policy reference (P2/P3): `rfandango/azahar-rf@1fcb439caad6d51df6940893b5ad76e83f435228`

## Verified CI gate

- Workflow: `.github/workflows/rf-p1-tests.yml` (host Catch2, no NRO build)
- Commit: `35d774400`
- Run: https://github.com/dororo42/dekopon-rf/actions/runs/50483446286
- Result: success — `All tests passed (1051 assertions in 4 test cases)`
- Scope: `src/tests/video_core/surface_params.cpp` + `src/video_core/rasterizer_cache/surface_params.cpp`
- Not covered: full emulator build, NRO build, Deko3D/NXVK, Switch hardware

## Device/runtime baseline (to be filled from real hardware)

- Atmosphere/Hekate version: TODO
- Switch system firmware: TODO
- Renderer: Deko3D (primary) / NXVK (secondary) — current test: TODO
- `uamrt.dnro` version: TODO
- `nvk.dnro` version: TODO
- Mode: handheld / docked: TODO
- Game Title ID / region / revision: TODO
- Resolution / preset / settings: TODO
- Save location and fixed test scenes: TODO
- Baseline NRO artifact and rollback copy: TODO

## Notes

- All builds and tests are executed by GitHub Actions; no local NRO/toolchain
  build is performed on the development machine.
- P1 Task A is deliberately pure geometry: no `AccelerateTextureCopy()` changes,
  no renderer/backend changes, no runtime settings changes.
