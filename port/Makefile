# Tux Racer 0.61 - Wii build (devkitPPC + libogc + SDL 1.2 + OpenGX + Jim Tcl)
ifeq ($(strip $(DEVKITPPC)),)
$(error "Set DEVKITPPC (run through devkitPro msys2)")
endif
include $(DEVKITPPC)/wii_rules

TARGET   := tuxracer
ROOT     := ..
GAMESRC  := $(ROOT)/src/tuxracer-0.61/src
JIMSRC   := $(ROOT)/jimtcl
BUILD    := build

PORTLIBS_WII := $(DEVKITPRO)/portlibs/wii
PORTLIBS_PPC := $(DEVKITPRO)/portlibs/ppc

GAME_C   := $(filter-out $(GAMESRC)/joystick.c,$(wildcard $(GAMESRC)/*.c))
GAME_CPP := $(wildcard $(GAMESRC)/*.cpp)
JIM_C    := $(addprefix $(JIMSRC)/,jim.c jim-subcmd.c jim-format.c jimregexp.c \
              jim-aio.c jim-file.c jim-readdir.c jim-regexp.c jim-package.c \
              jim-array.c jimiocompat.c utf8.c jim-nosignal.c)
PORT_C   := tclcompat/tcl_jim.c jim/_load-static-exts.c jim/_glob.c \
            jim/_stdlib.c jim/_tclcompat.c $(wildcard wii/*.c)

OBJS := $(patsubst %.c,$(BUILD)/game/%.o,$(notdir $(GAME_C))) \
        $(patsubst %.cpp,$(BUILD)/game/%.o,$(notdir $(GAME_CPP))) \
        $(patsubst %.c,$(BUILD)/jim/%.o,$(notdir $(JIM_C))) \
        $(patsubst %.c,$(BUILD)/port/%.o,$(notdir $(PORT_C)))

INCLUDES := -I. -Iwii -Itclcompat -Ijim -I$(JIMSRC) -I$(GAMESRC) \
            -I$(PORTLIBS_WII)/include -I$(PORTLIBS_WII)/include/SDL \
            -I$(PORTLIBS_PPC)/include -I$(LIBOGC_INC)

COMMON   := -O2 -g -G0 -fsigned-char $(EXTRA) -Wall -Wno-unused $(MACHDEP) $(INCLUDES) -DGEKKO -DHAVE_CONFIG_H \
            -include wii/wii_compat.h
CFLAGS   := $(COMMON) -std=gnu99 -fcommon
CXXFLAGS := $(COMMON)
JIMFLAGS := -O2 -g -G0 $(MACHDEP) -Ijim -I$(JIMSRC) -I$(LIBOGC_INC) -D_GNU_SOURCE -std=gnu99

LDFLAGS  := -g $(MACHDEP) -Wl,--wrap=SYS_Report -Wl,-Map,$(BUILD)/$(TARGET).map
LIBS     := -L$(PORTLIBS_WII)/lib -L$(PORTLIBS_PPC)/lib -L$(LIBOGC_LIB) \
            -lSDL_mixer -lSDLmain -lSDL -lGLU -lopengx \
            -lvorbisfile -lvorbis -logg -lmodplug -lmad \
            -laesnd -lwiiuse -lbte -lwiikeyboard -lfat -logc -lm -lstdc++

vpath %.c   $(GAMESRC) $(JIMSRC) tclcompat jim wii
vpath %.cpp $(GAMESRC)

all: $(TARGET).dol

$(TARGET).dol: $(TARGET).elf
	elf2dol $< $@

$(TARGET).elf: $(OBJS)
	$(CXX) $(LDFLAGS) $(OBJS) $(LIBS) -o $@

$(BUILD)/game/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@
$(BUILD)/game/%.o: %.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@
$(BUILD)/jim/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(JIMFLAGS) -c $< -o $@
$(BUILD)/port/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).dol

.PHONY: all clean

# every object depends on the force-included compat header
$(OBJS): wii/wii_compat.h
