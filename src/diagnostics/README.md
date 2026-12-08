# Diagnostics

Measurement and regression utilities support frame timing, reference replays, physics probes, streaming budgets and native diagnostics.

- [Frame metrics](frame_metrics.hpp), [performance profile](performance_profile.hpp) and [runtime budget](runtime_budget.hpp).
- [Reference replay](reference_replay.hpp) and [physics probes](physics_probes.hpp).
- [Developer center core](developer_center_core.hpp) and [PSP implementation](psp_developer_center.cpp).
- [Native suites](psp_diagnostic_suites.inc) and [suite fragments](psp_suites/): advanced diagnostic implementation, included in dependency order by the entry point.

Keep diagnostic execution and storage separate from normal play. Advanced native suites are controlled by JK_DEV_TOOLS. See [testing](../../docs/TESTING.md).
