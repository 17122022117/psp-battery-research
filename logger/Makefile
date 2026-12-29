TARGET = battlog
OBJS = main.o exports.o
USE_KERNEL_LIBC = 1
USE_KERNEL_LIBS = 1
BUILD_PRX = 1
PRX_EXPORTS = exports.exp
CFLAGS = -O2 -G0 -Wall -fno-builtin-printf
LIBS = -lpspsystemctrl_kernel -lpspinit_kernel_660 -lpspkernel -lpsprtc -lgcc
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build_prx.mak
