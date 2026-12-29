# PSP battery gauge research (started 2026-12-29)
Goal: believable battery % on a PSP 3000 (TA-092, ARK) with an Ostent "1800 mAh" battery.

## Findings (from BatterySteve logs in logs/batterysteve, `tools/analyze.py`)
- The pack reports full = 1790 mAh always. Remaining mAh follows VOLTAGE, not counted charge: settled samples
  at the same voltage agree within ~36 mAh (median) across all runs, clocks and brightness levels.
- While falling, remaining mAh is limited to about 16 mAh per 30 s (~1.8 %/min).
- "Minutes left" implies a constant 224-231 mA at 222 and 333 MHz alike, so reported current looks fake. Raw current not read yet.
- All complete runs end with 72 mAh / 3.67 V held for 2-4 min. Unknown if that cutoff is early.
- 3000 run (222 MHz, 60 %): 7h19m. The 7h43m run (222 MHz, 40 %) is logged as a PSP 1000 (TA-079v3).
- Sleep jump is NOT measured yet; voltage recovering at rest is the likely cause.
- A plain voltage->% curve (`tools/crosscheck.py`) does NOT reliably beat the pack across runs. Need load + time in the model.

- Confirmed 2026-12-29: the PSP 1000 runs used a DIFFERENT battery (2500 mAh). Only score.final.txt (3000, 7h19m) is
  the Ostent 1800. Tune on that only. Both packs report 1790 mAh full and share the same voltage->mAh mapping and fall limit,
  so probably the same kind of gauge. crosscheck.py mostly compares different cells, so it says little about a curve for one pack.

- Logger check 2026-12-29: raw current is exactly -224 mA at both 222 and 333 MHz, cycle count 0, voltage in ~6 mV steps.
  Raw mAh fell ~30 mAh/min in both, far more than 224 mA would use (~3.7 mAh/min).

## Firmware (uOFW src/kd/power/battery.c)
- power.prx polls sceSysconBatteryGetStatusCap; % = remaining / max(0.9*full, 0.95*highest remaining seen); that peak resets on wake.
- Planned hook: that import inside power.prx, so icon, callbacks and time left all agree. Untested.
- Changing remaining mAh also affects scePowerIsSuspendRequired: never hide a real low battery.

## Next
1. DONE 2026-12-29: read-only logger (logger/) built and installed. Confirmed on the XMB and in the ReSA homebrew game (second session in logs/battlog/2026-12-29-check.csv, no app name reported). Logs to ms0:/SEPLUGINS/battlog.csv.
2. Full charge, then a full BatterySteve run WITH the logger on (333 MHz, the clock now used daily, usual brightness, no sleeps).
3. Separate short session with load changes and sleeps; then build the estimator (time-based drain, slowly corrected by voltage).
