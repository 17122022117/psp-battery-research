# PSP battery gauge research

Some third-party PSP batteries report a charge that drops too fast in use, then
jumps up after the PSP has been asleep. This project is about finding out why,
and correcting it with a plugin.

**Status: research. There is no fix yet.** The logger plugin works on the XMB of
a PSP 3000, but has not been confirmed inside games yet.

## Findings so far

From [BatterySteve](https://github.com/PSP-Archive/BatterySteve) runs with two
third-party batteries, sold as 1800 mAh (PSP 3000) and 2500 mAh (PSP 1000):

- Both report a full capacity of 1790 mAh.
- The reported mAh follows voltage. It does not look like counted charge.
- The reported mAh falls by about 16 mAh per 30 seconds at most in nearly all samples.
- "Minutes left" implies about 225-230 mA whatever the load, so the reported
  current is probably not a real measurement.
- On the PSP 3000 run, the PSP showed 37 % with half of the runtime left.

Not measured yet: the jump after sleep. The likely cause is voltage recovering
while the battery rests.

[NOTES.md](NOTES.md) has the details, including how the firmware computes the percentage.

## What's here

| Path | What |
|---|---|
| `logger/` | `battlog`, a read-only kernel plugin that logs battery data to CSV |
| `logs/batterysteve/` | The BatterySteve runs |
| `tools/analyze.py` | Compares reported charge with runtime left |
| `tools/crosscheck.py` | Tests a voltage curve from one run on the others |

```
python3 tools/analyze.py logs/batterysteve/score.final.txt
```

## Logger

Build it with [pspdev](https://github.com/pspdev/pspdev): `make -C logger`.

Copy `battlog.prx` to `ms0:/SEPLUGINS/` and add this to `PLUGINS.TXT` (ARK):

```
always, ms0:/SEPLUGINS/battlog.prx, on
```

It writes `ms0:/SEPLUGINS/battlog.csv`: every 5 seconds, and every second for a
while after waking. It hooks nothing, changes no settings, and does not write
while USB mode is on. `-99999` means a value could not be read.

It is written for 6.60/6.61 and the PSP 1000, 2000 and 3000. The PSP Go and
Street have no gauge in the battery. If the PSP does not start properly, hold
START while it boots to skip plugins on ARK. Use at your own risk.

## Credits

[uOFW](https://github.com/uofw/uofw) for the reverse-engineered power and syscon
drivers, [ARK](https://github.com/PSP-Archive/ARK-4), and BatterySteve by Koutsie.

MIT licensed. Written with the help of Claude.
