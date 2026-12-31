# NeoEnabler's 8 GiB code in RDR2 PS5 PORT

Source: https://github.com/gasb07/NeoEnabler by gasb07 and contributors, GPL-3.0-only, commit ba639a7 (0.9.0). In
0.9.1 these files are the same.

Files: `neo_budget_data.h`, `budget_mount_hook.h`, `budget_mount_control.h`, `shellcore_suspend.h`, `step_shim.S`,
`step_shim.ld`, `step_shim_data.h`, `neo_budget.h` (kept for reference, not built).

Changed here:

- A row for firmware 14.23 in `neo_budget_data.h` and in `budget_mount_hook.h`. NeoEnabler's own tests for both
  tables pass with it. It has not been used on a console.
- `BM_RETRY_PROTECTION` in `budget_mount_hook.h`: one more look at a page's rights, because on 14.x that look fails
  now and then. It is 0 in the file, which is NeoEnabler's way, and `src/mem8gb.h` sets it to 1.

`src/mem8gb.h` calls this code in the order NeoEnabler's manager does. The manager does everything in one thread.
Here a second thread answers the hook while the console starts the game, so every kernel call takes the lock in
`src/klock.h`.
