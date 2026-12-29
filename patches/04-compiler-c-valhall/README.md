# 04-compiler-c-valhall

Bifrost/Valhall C compiler (`-Dpanfrost-rust=false`) and shared NIR passes.

- `0001-panfrost-bi-ra-liveness-before-lower-spill-0097.patch`: Compute `bi_compute_liveness_ssa` and `bi_calc_register_demand` before `bi_lower_spill()` while IR is still in strict SSA form.
- `0002-nir-opt-large-constants-copy-deref-ndebug-0098.patch`: Mark both `copy_deref` operands non-constant instead of silently skipping under `b_ndebug=true`.
