## Haiku Generic Build Makefile ##
# Native build on RenkuOS/Haiku: `make` (on a gcc2 hybrid, `setarch x86
# make`). Needs haiku_devel, whose private headers the terminal code uses.
# Cross builds: tools/cross-build.sh.
NAME = ROca
TYPE = APP
APP_MIME_SIG = application/x-vnd.rainygirl-ROca

SRCS = $(wildcard src/*.cpp) $(wildcard src/term/*.cpp) $(wildcard src/term/*.c)

RDEFS = src/app.rdef src/term/XColors.rdef
RSRCS =

PRIVATE = /boot/system/develop/headers/private
LIBS = be tracker textencoding localestub stdc++
LIBPATHS =
SYSTEM_INCLUDE_PATHS = $(PRIVATE) $(PRIVATE)/shared $(PRIVATE)/kernel \
	$(PRIVATE)/libroot $(PRIVATE)/system $(PRIVATE)/textencoding \
	$(PRIVATE)/interface
LOCAL_INCLUDE_PATHS = src src/term
OPTIMIZE := FULL
LOCALES =
DEFINES =
WARNINGS =
SYMBOLS =
DEBUGGER =
COMPILER_FLAGS = -Wno-multichar
LINKER_FLAGS =
APP_VERSION =
DRIVER_PATH =

include /boot/system/develop/etc/makefile-engine
