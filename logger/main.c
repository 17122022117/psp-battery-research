/* battlog: read-only battery logger for the PSP.
 * Only uses the battery queries Sony's own power driver already makes.
 * Hooks nothing and changes no battery, power or charging setting. */
#include <pspkernel.h>
#include <psprtc.h>
#include <pspinit.h>
#include <systemctrl.h>
#include <stdio.h>
#include <string.h>

PSP_MODULE_INFO("battlog", 0x1007, 1, 1);

#define LOG_PATH    "ms0:/SEPLUGINS/battlog.csv"
#define MAX_FILE    (16 * 1024 * 1024)
#define BUF_SIZE    (12 * 1024)
#define LINE_MAX_   256
#define NA          (-99999)

static char buf[BUF_SIZE];
static int used, dropped, stop;

static int (*GetStatusCap)(u32 *, int *);
static int (*GetFull)(int *), (*GetTemp)(int *), (*GetVolt)(int *), (*GetElec)(int *);
static int (*GetCycle)(int *), (*GetLimit)(int *);
static int (*IsAc)(void), (*GetSupply)(u32 *);
static int (*Percent)(void), (*RemainCap)(void), (*Resumes)(void), (*Cpu)(void), (*Bus)(void);
static void (*Brightness)(int *, int *);

static void *find(const char *mod, const char *lib, u32 nid)
{
	return (void *)sctrlHENFindFunction(mod, lib, nid);
}

static void resolve(void)
{
	static const char *S = "sceSYSCON_Driver", *SL = "sceSyscon_driver";
	static const char *P = "scePower_Service", *PL = "scePower_driver";
	GetStatusCap = find(S, SL, 0x85F5F601);
	GetFull      = find(S, SL, 0x4C871BEA);
	GetTemp      = find(S, SL, 0xCE8B6633);
	GetVolt      = find(S, SL, 0xA7DB34BB);
	GetElec      = find(S, SL, 0x483088B0);
	GetCycle     = find(S, SL, 0x68AF19F1);
	GetLimit     = find(S, SL, 0x4D5A19BB);
	IsAc         = find(S, SL, 0xA3406117);
	GetSupply    = find(S, SL, 0x22240B41);
	Percent      = find(P, PL, 0x31AEA94C);
	RemainCap    = find(P, PL, 0x41ADFF48);
	Resumes      = find(P, PL, 0xB45C9066);
	Cpu          = find(P, PL, 0xFDB5BFE9);
	Bus          = find(P, PL, 0x04711DFB);
	Brightness   = find("sceDisplay_Service", "sceDisplay_driver", 0x0043973F);
}

static int ask(int (*f)(int *))
{
	int v = NA;
	if (!f || f(&v) < 0) return NA;
	return v;
}

static int call(int (*f)(void)) { return f ? f() : NA; }

/* The PC owns the card while USB mode is on: never write then. */
static int usb_mode(void)
{
	return sceKernelFindModuleByName("sceUSB_Stor_Driver") != NULL;
}

static void add(const char *s, int n)
{
	if (used + n > BUF_SIZE) { dropped++; return; }
	memcpy(buf + used, s, n);
	used += n;
}

static void flush(void)
{
	int fd, size, n;
	if (!used || usb_mode()) return;
	fd = sceIoOpen(LOG_PATH, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_APPEND, 0777);
	if (fd < 0) return;                     /* keep the data, retry later */
	size = sceIoLseek32(fd, 0, PSP_SEEK_END);
	if (size >= MAX_FILE) stop = 1;
	else {
		n = sceIoWrite(fd, buf, used);
		if (n >= used) used = 0;
		else if (n > 0) { memmove(buf, buf + n, used - n); used -= n; }
	}
	sceIoClose(fd);
}

static u32 rtc_seconds(void)
{
	u64 t = 0;
	sceRtcGetCurrentTick(&t);
	return (u32)(t / 1000000 - 62135596800ULL); /* year 1 -> 1970, PSP clock */
}

static int sample(int resumes)
{
	static char line[LINE_MAX_];
	u32 status = 0, supply = 0;
	int raw = NA, level = NA, unk = 0, mv, n;

	if (!GetStatusCap || GetStatusCap(&status, &raw) < 0) raw = NA;
	if (GetSupply) GetSupply(&supply);
	if (Brightness) Brightness(&level, &unk);
	mv = ask(GetVolt);

	n = sprintf(line, "%lu,%lu,%d,%d,%08lX,%02lX,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\r\n",
		rtc_seconds(), (u32)(sceKernelGetSystemTimeWide() / 1000), resumes,
		IsAc ? (IsAc() & 0xFF) : NA, supply, status,
		raw, ask(GetFull), mv, ask(GetElec), ask(GetTemp), ask(GetCycle), ask(GetLimit),
		call(Percent), call(RemainCap), call(Cpu), call(Bus), level, usb_mode(), dropped);
	add(line, n);
	return mv;
}

static int worker(SceSize args, void *argp)
{
	static char head[LINE_MAX_ * 2];
	const char *app;
	int resumes, now, tick = 0, fast = 0, since_flush = 25, mv = NA, n;

	sceKernelDelayThread(8 * 1000 * 1000);  /* let the app finish loading */
	resolve();

	app = sceKernelInitFileName();
	if (app && strlen(app) > 150) app = "(long path)";
	n = sprintf(head, "# battlog 1.1 app=%s apitype=%x\r\n"
		"# rtc,up_ms,resumes,ac,supply,status,raw_mah,full_mah,mv,ma,temp,cycle,limit,"
		"sony_pct,sony_mah,cpu,bus,bright,usb,dropped\r\n", app ? app : "(none)", sceKernelInitApitype());
	add(head, n);
	resumes = call(Resumes);

	while (!stop) {
		now = call(Resumes);
		if (now != resumes) {           /* woke up: sample every second for 90 s */
			resumes = now;
			fast = 90;
			since_flush = 0;        /* give the card time to come back */
		}
		if (fast > 0 || tick % 5 == 0) mv = sample(resumes);
		if (fast > 0) fast--;
		tick++;
		since_flush++;
		/* every 30 s, or every 5 s when nearly empty so the end isn't lost */
		if (since_flush >= 30 || (mv > 0 && mv < 3700 && since_flush >= 5)) {
			flush();
			since_flush = 0;
		}
		sceKernelDelayThread(1000 * 1000);
	}
	return sceKernelExitDeleteThread(0);
}

int module_start(SceSize args, void *argp)
{
	int th = sceKernelCreateThread("battlog", worker, 0x10, 0x2000, 0, NULL);
	if (th >= 0) sceKernelStartThread(th, 0, NULL);
	return 0;
}

int module_stop(SceSize args, void *argp) { return 0; }
