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

## Next (RESUME HERE, paused 2026-12-29 while data is collected)
Logger 1.0 is installed on the PSP and confirmed. Waiting for two recordings in ms0:/SEPLUGINS/battlog.csv:
1. Full charge, then BatterySteve at 333 MHz, usual brightness, no sleeps, until it dies.
2. Recharge, then about 1 h of normal use on battery with 3-4 sleeps of 5-10 min.

Then:
- Mount the card read-only and copy battlog.csv and the BatterySteve folder's score*.txt and logs/ here.
  Sessions start at each "# battlog" line; ReSA reports no app name, so tell sessions apart by time and clock.
- Check whether raw mAh jumps after a wake (gauge) or only sony_pct does (firmware peak reset).
- Build the estimator (time-based drain by clock and brightness, slowly corrected by voltage) and replay both recordings
  through it on the PC before writing the correcting plugin.
- Remove battlog from PLUGINS.TXT when finished (original list: backup/PLUGINS.TXT, not in git).
