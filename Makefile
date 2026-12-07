# Makefile -- build AngbandTk 2.9.2r2 / OmnibandTk 1.4 on Windows with
# MSYS2 MinGW-w64 (32-bit, i686).  Run from the MSYS2 "MINGW32" shell:
#
#     make            build everything into ./build
#     make dist       assemble a runnable game in ./dist/OmnibandTk
#     make clean
#
# This replaces Tim Baker's JamTk/Jam build.  Each section below mirrors
# one of the original *.jamtk files (same sources, same defines).
#
# The game must be 32-bit: it links against the original tcl83.dll /
# tk83.dll (TclTk-8.3.3/bin), and Tcl/Tk 8.3 predates Win64 support.

CC      := gcc
AR      := ar
WINDRES := windres

B    := build
DIST := dist/OmnibandTk

# ---------------------------------------------------------------------------
# Tcl/Tk 8.3.3: headers from the source trees, DLLs from the binary bundle
# ---------------------------------------------------------------------------

TCL_SRC := tcl8.3.3
TK_SRC  := tk8.3.3
TCLTK   := TclTk-8.3.3
TCL_DLL := $(TCLTK)/bin/tcl83.dll
TK_DLL  := $(TCLTK)/bin/tk83.dll

TCL_INC := -I$(TCL_SRC)/generic -I$(TCL_SRC)/win
TK_INC  := -I$(TK_SRC)/generic -I$(TK_SRC)/win -I$(TK_SRC)/xlib

COMMONTK := OmnibandTk
MISC_INC := -I$(COMMONTK)/src/misc
DLL_INC  := -I$(COMMONTK)/src/common-dll
DBWIN_INC := -Idbwin/lib

# Old (1997-2001) C code: build in gnu89 mode, allow tentative definitions
# shared across files (-fcommon) and downgrade the GCC 14+ hard errors
# (implicit decls, pointer mismatches) back to warnings.
CSTD   := -std=gnu89 -fcommon -fpermissive -fno-strict-aliasing
OPT    := -O2 -pipe
WARN   := -w
CFLAGS ?=
BASE   := $(OPT) $(CSTD) $(WARN) -DPLATFORM_WIN -DWINVER=0x0500 -D_WIN32_WINNT=0x0500 $(CFLAGS)

LDFLAGS_DLL := -shared -mwindows -s -static-libgcc
LDFLAGS_EXE := -mwindows -s -static-libgcc

.PHONY: all dist clean libs tcltk-check
all: tcltk-check \
     $(B)/angband.exe \
     $(B)/common.dll \
     $(B)/zlib.dll \
     $(B)/sound-nocard.dll \
     $(B)/sound-directsound.dll \
     $(B)/dbwin.dll \
     $(B)/tclzip.dll \
     $(B)/tkhtml.dll \
     $(B)/angband.dll \
     $(B)/borg.dll

tcltk-check:
	@test -f $(TCL_DLL) || { echo "Missing $(TCL_DLL)"; exit 1; }
	@test -f $(TCL_SRC)/generic/tcl.h || { echo "Missing $(TCL_SRC) sources"; exit 1; }
	@test -f $(TK_SRC)/generic/tk.h || { echo "Missing $(TK_SRC) sources"; exit 1; }
	@case "`$(CC) -dumpmachine`" in i686-*) ;; *) \
	  echo "ERROR: need the 32-bit compiler. Use the MSYS2 MINGW32 shell"; \
	  echo "       (or put C:/msys64/mingw32/bin first on PATH)."; exit 1;; esac

# Helper: compile rule for one source directory.
#   $(call objs,<builddir>,<sources>)
objs = $(addprefix $(B)/$(1)/,$(notdir $(2:.c=.o)))

# ---------------------------------------------------------------------------
# dbwin/lib/dbwin.jamtk  -> libdbwin.a
# ---------------------------------------------------------------------------
DBWIN_OBJS := $(call objs,dbwin,dbwin.c)
$(B)/dbwin/%.o: dbwin/lib/%.c | $(B)/dbwin
	$(CC) -c $(BASE) $(DBWIN_INC) -o $@ $<
$(B)/libdbwin.a: $(DBWIN_OBJS)
	$(AR) rcs $@ $^

# ---------------------------------------------------------------------------
# OmnibandTk/src/misc/misc.jamtk  -> libmisc.a
# ---------------------------------------------------------------------------
MISC_OBJS := $(call objs,misc,shlib.c stubs.c)
$(B)/misc/%.o: $(COMMONTK)/src/misc/%.c | $(B)/misc
	$(CC) -c $(BASE) $(MISC_INC) $(TCL_INC) -o $@ $<
$(B)/libmisc.a: $(MISC_OBJS)
	$(AR) rcs $@ $^

# ---------------------------------------------------------------------------
# JamTk/extra/jamtk.jamtk  -> tclstub83.a / tkstub83.a
# ---------------------------------------------------------------------------
$(B)/stubs/tclStubLib.o: $(TCL_SRC)/generic/tclStubLib.c | $(B)/stubs
	$(CC) -c $(BASE) -DBUILD_tcl -DSTATIC_BUILD $(TCL_INC) -o $@ $<
$(B)/stubs/tkStubLib.o: $(TK_SRC)/generic/tkStubLib.c | $(B)/stubs
	$(CC) -c $(BASE) $(TCL_INC) $(TK_INC) -o $@ $<
$(B)/tclstub83.a: $(B)/stubs/tclStubLib.o
	$(AR) rcs $@ $^
$(B)/tkstub83.a: $(B)/stubs/tkStubLib.o
	$(AR) rcs $@ $^

# ---------------------------------------------------------------------------
# zlib.dll  (OmnibandTk/lib/zlib.dll; boot loads it by name, TclZip uses it)
# Built from MSYS2's static libz.a so no extra download is needed.
# ---------------------------------------------------------------------------
LIBZ_A := $(shell $(CC) -print-file-name=libz.a 2>/dev/null)
$(B)/zlib.dll: | $(B)
	$(CC) -shared -s -static-libgcc -o $@ \
	  -Wl,--whole-archive $(LIBZ_A) -Wl,--no-whole-archive \
	  -Wl,--out-implib,$(B)/libzlib.dll.a
$(B)/libzlib.dll.a: $(B)/zlib.dll

# ---------------------------------------------------------------------------
# OmnibandTk/src/common-dll/common-dll.jamtk  -> common.dll
# ---------------------------------------------------------------------------
COMMON_SRCS := cmdinfo-dll.c icon-dll.c qebind-dll.c map-dll.c \
	memory-dll.c plat-dll.c struct-dll.c TclTk-dll.c util-dll.c \
	widget1-dll.c widget2-dll.c
COMMON_OBJS := $(call objs,common-dll,$(COMMON_SRCS))
$(B)/common-dll/%.o: $(COMMONTK)/src/common-dll/%.c | $(B)/common-dll
	$(CC) -c $(BASE) -DBUILD_icon_dll $(MISC_INC) $(DLL_INC) $(DBWIN_INC) \
	  $(TCL_INC) $(TK_INC) -o $@ $<
$(B)/common.dll: $(COMMON_OBJS) $(B)/libmisc.a $(B)/libdbwin.a
	$(CC) $(LDFLAGS_DLL) -o $@ $(COMMON_OBJS) $(B)/libmisc.a $(B)/libdbwin.a \
	  $(TCL_DLL) $(TK_DLL) -Wl,--out-implib,$(B)/libcommon.dll.a
$(B)/libcommon.dll.a: $(B)/common.dll

# ---------------------------------------------------------------------------
# OmnibandTk/src/boot/boot.jamtk  -> angband.exe (the launcher)
# ---------------------------------------------------------------------------
$(B)/boot/main-boot.o: $(COMMONTK)/src/boot/main-boot.c | $(B)/boot
	$(CC) -c $(BASE) -DUSE_TCL_STUBS '-DSHLIB_SUF=".dll"' $(MISC_INC) \
	  $(DBWIN_INC) $(TCL_INC) -o $@ $<
$(B)/boot/angband.rc.o: $(COMMONTK)/src/boot/angband.rc | $(B)/boot
	$(WINDRES) --include-dir=$(COMMONTK)/tk/image -i $< -o $@
$(B)/angband.exe: $(B)/boot/main-boot.o $(B)/boot/angband.rc.o \
		$(B)/libmisc.a $(B)/tclstub83.a $(B)/libdbwin.a
	$(CC) $(LDFLAGS_EXE) -o $@ $^

# ---------------------------------------------------------------------------
# OmnibandTk/src/sound/NoSoundCard/sound.jamtk  -> sound-nocard.dll
# OmnibandTk/src/sound/DirectSound/sound.jamtk  -> sound-directsound.dll
# ---------------------------------------------------------------------------
SOUND_FLAGS := $(BASE) -DBUILD_icon_dll -DBUILD_sound_dll $(DLL_INC) \
	$(DBWIN_INC) $(TCL_INC)
$(B)/sound/nosoundcard.o: $(COMMONTK)/src/sound/NoSoundCard/nosoundcard.c | $(B)/sound
	$(CC) -c $(SOUND_FLAGS) -o $@ $<
$(B)/sound-nocard.dll: $(B)/sound/nosoundcard.o
	$(CC) $(LDFLAGS_DLL) -o $@ $^
$(B)/sound/directsound.o: $(COMMONTK)/src/sound/DirectSound/directsound.c | $(B)/sound
	$(CC) -c $(SOUND_FLAGS) -o $@ $<
$(B)/sound-directsound.dll: $(B)/sound/directsound.o $(B)/libdbwin.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^ -ldsound -lwinmm -ldxguid

# ---------------------------------------------------------------------------
# dbwin/tcl/dbwin.jamtk  -> dbwin.dll (Tcl package "dbwin")
# ---------------------------------------------------------------------------
$(B)/dbwin-tcl/dbwin.o: dbwin/tcl/dbwin.c | $(B)/dbwin-tcl
	$(CC) -c $(BASE) -DUSE_TCL_STUBS $(DBWIN_INC) $(TCL_INC) -o $@ $<
$(B)/dbwin.dll: $(B)/dbwin-tcl/dbwin.o $(B)/libdbwin.a $(B)/tclstub83.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^

# ---------------------------------------------------------------------------
# TclZip/tclzip.jamtk  -> tclzip.dll (Tcl package "zip")
# ---------------------------------------------------------------------------
TCLZIP_OBJS := $(call objs,tclzip,tclzip.c unzip.c zip.c)
$(B)/tclzip/%.o: TclZip/%.c | $(B)/tclzip
	$(CC) -c $(BASE) -DUSE_TCL_STUBS $(TCL_INC) -o $@ $<
$(B)/tclzip.dll: $(TCLZIP_OBJS) $(B)/libzlib.dll.a $(B)/tclstub83.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^

# ---------------------------------------------------------------------------
# TkHTML/tkhtml.jamtk  -> tkhtml.dll (Tcl package "Tkhtml")
# ---------------------------------------------------------------------------
TKHTML_SRCS := htmlcmd.c htmldraw.c htmlextra-tnb.c htmlexts.c \
	htmlform.c htmlimage.c htmlindex.c htmllayout.c htmlparse.c \
	htmlsizer.c htmltable.c htmltcl.c htmltest.c htmltokens.c htmlurl.c \
	htmlwidget.c
TKHTML_OBJS := $(call objs,tkhtml,$(TKHTML_SRCS))
$(B)/tkhtml/%.o: TkHTML/src/%.c | $(B)/tkhtml
	$(CC) -c $(BASE) -DHAVE_STRICMP -DUSE_TCL_STUBS -DUSE_TK_STUBS \
	  -ITkHTML/src $(TCL_INC) $(TK_INC) -o $@ $<
$(B)/tkhtml.dll: $(TKHTML_OBJS) $(B)/tclstub83.a $(B)/tkstub83.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^

# ---------------------------------------------------------------------------
# AngbandTk/angbandtk.jamtk  -> angband.dll (the variant)
# ---------------------------------------------------------------------------
ANG_FLAGS := $(BASE) -DANGBANDTK -DALLOW_BORG -DBORG_TK \
	-IAngbandTk/src -I$(COMMONTK)/src/common $(MISC_INC) $(DLL_INC) \
	$(DBWIN_INC) $(TCL_INC) $(TK_INC)

LIBANGBAND_SRCS := birth.c cave.c cmd1.c cmd2.c cmd3.c cmd4.c cmd5.c \
	cmd6.c dungeon.c files.c generate.c init1.c init2.c load1.c load2.c \
	melee1.c melee2.c monster1.c monster2.c object1.c object2.c randart.c \
	save.c spells1.c spells2.c store.c tables.c util.c variable.c \
	wizard1.c wizard2.c xtra1.c xtra2.c z-form.c z-rand.c z-term.c \
	z-util.c z-virt.c
LIBANGTK_SRCS := bind.c birth-tnb.c canv-widget.c const.c debug.c \
	describe.c file_character.c icon1.c icon2.c interp1.c \
	interp2.c map.c plat.c r_info.c savefile.c setting.c sound.c struct.c \
	town.c util-tnb.c widget.c widget-iso.c wor.c

LIBANGBAND_OBJS := $(call objs,angband,$(LIBANGBAND_SRCS))
LIBANGTK_OBJS   := $(call objs,angtk,$(LIBANGTK_SRCS) main-tnb.c)

$(B)/angband/%.o: AngbandTk/src/%.c | $(B)/angband
	$(CC) -c $(ANG_FLAGS) -o $@ $<
$(B)/angtk/%.o: $(COMMONTK)/src/common/%.c | $(B)/angtk
	$(CC) -c $(ANG_FLAGS) -o $@ $<

$(B)/angband.dll: $(LIBANGTK_OBJS) $(LIBANGBAND_OBJS) $(B)/libcommon.dll.a \
		$(B)/libmisc.a $(B)/libdbwin.a AngbandTk/angband.def
	$(CC) $(LDFLAGS_DLL) -o $@ $(LIBANGTK_OBJS) $(LIBANGBAND_OBJS) \
	  AngbandTk/angband.def $(B)/libcommon.dll.a $(B)/libmisc.a \
	  $(B)/libdbwin.a $(TCL_DLL) $(TK_DLL) \
	  -Wl,--out-implib,$(B)/libangband.dll.a
$(B)/libangband.dll.a: $(B)/angband.dll

# ---------------------------------------------------------------------------
# AngbandTk/borg/apw292/borg.jamtk  -> borg.dll (APWBorg, optional)
# ---------------------------------------------------------------------------
BORG_SRCS := borg1.c borg2.c borg3.c borg4.c borg5.c borg6.c borg7.c \
	borg8.c borg9.c
BORG_OBJS := $(call objs,borg,$(BORG_SRCS))
$(B)/borg/%.o: AngbandTk/borg/apw292/src/%.c | $(B)/borg
	$(CC) -c $(BASE) -DANGBANDTK -DBORG_BUILD -DBORG_TK -DALLOW_BORG \
	  -IAngbandTk/borg/apw292/src -IAngbandTk/src -I$(COMMONTK)/src/common \
	  $(MISC_INC) $(DLL_INC) $(DBWIN_INC) $(TCL_INC) $(TK_INC) -o $@ $<
$(B)/borg.dll: $(BORG_OBJS) $(B)/libangband.dll.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^

# ---------------------------------------------------------------------------
# Build directories
# ---------------------------------------------------------------------------
BUILD_DIRS := $(B) $(addprefix $(B)/,dbwin misc stubs common-dll boot sound \
	dbwin-tcl tclzip tkhtml angband angtk borg)
$(BUILD_DIRS):
	mkdir -p $@

# ---------------------------------------------------------------------------
# dist: lay out a runnable tree exactly like the original Windows release
#
#   OmnibandTk/angband.exe
#   OmnibandTk/lib/{common,zlib,sound-*}.dll, TclZip/, TkHtml/, Dbwin/
#   OmnibandTk/lib/TclTk-8.3.3/        (Tcl/Tk runtime)
#   OmnibandTk/tk/...                  (shared Tcl scripts + image/)
#   OmnibandTk/variant/AngbandTk/      (angband.dll, borg.dll, lib/, tk/)
# ---------------------------------------------------------------------------
PREBUILT := prebuilt

dist: all
	rm -rf $(DIST)
	mkdir -p $(DIST)/variant/AngbandTk
	cp -r $(COMMONTK)/lib $(COMMONTK)/tk $(COMMONTK)/ReadMe $(DIST)/
	cp $(B)/angband.exe $(DIST)/
	cp $(B)/common.dll $(B)/zlib.dll $(B)/sound-nocard.dll \
	   $(B)/sound-directsound.dll $(DIST)/lib/
	cp $(B)/tclzip.dll $(DIST)/lib/TclZip/
	cp $(B)/tkhtml.dll $(DIST)/lib/TkHtml/
	cp $(B)/dbwin.dll  $(DIST)/lib/Dbwin/
	cp -r $(TCLTK) $(DIST)/lib/
	if [ -d $(PREBUILT) ]; then cp -r $(PREBUILT)/. $(DIST)/; fi
	cp -r AngbandTk/lib AngbandTk/tk AngbandTk/ReadMe $(DIST)/variant/AngbandTk/
	cp $(B)/angband.dll $(DIST)/variant/AngbandTk/
	# Optional APWBorg: same layout as borg.jamtk ("InstallLib $(DOT)")
	mkdir -p $(DIST)/variant/AngbandTk/borg/apw292
	cp -r AngbandTk/borg/borg.tcl AngbandTk/borg/msgs $(DIST)/variant/AngbandTk/borg/
	cp -r AngbandTk/borg/apw292/borg.tcl AngbandTk/borg/apw292/borg.prf \
	   AngbandTk/borg/apw292/borg.info AngbandTk/borg/apw292/data \
	   $(B)/borg.dll $(DIST)/variant/AngbandTk/borg/apw292/
	@echo
	@echo "Done. Run $(DIST)/angband.exe"

clean:
	rm -rf $(B)

# ZAngbandTk -> build/zangband/angband.dll
ZANG_FLAGS := $(BASE) -DZANGBANDTK -IZAngbandTk/src -I$(COMMONTK)/src/common $(MISC_INC) $(DLL_INC) $(DBWIN_INC) $(TCL_INC) $(TK_INC)
LIBZANGBAND_SRCS := artifact.c avatar.c birth.c bldg.c cave.c cmd1.c cmd2.c cmd3.c cmd4.c cmd5.c cmd6.c dungeon.c effects.c files.c flavor.c generate.c grid.c init1.c init2.c load.c melee1.c melee2.c mind.c monster1.c monster2.c mspells1.c mspells2.c mutation.c notes.c obj_kind.c object1.c object2.c racial.c rooms.c save.c scores.c script.c spells1.c spells2.c spells3.c store.c streams.c tables.c util.c variable.c wild.c wizard1.c wizard2.c xtra1.c xtra2.c z-form.c z-rand.c z-term.c z-util.c z-virt.c
LIBZANGTK_SRCS := bind.c birth-tnb.c canv-widget.c const.c debug.c describe.c file_character.c icon1.c icon2.c interp1.c interp2.c map.c plat.c r_info.c savefile-z.c setting.c sound.c struct.c town.c util-tnb.c widget.c widget-iso.c wor-z.c
$(B)/zangband/%.o: ZAngbandTk/src/%.c
	mkdir -p $(B)/zangband && $(CC) -c $(ZANG_FLAGS) -o $@ $<
$(B)/zangtk/%.o: $(COMMONTK)/src/common/%.c
	mkdir -p $(B)/zangtk && $(CC) -c $(ZANG_FLAGS) -o $@ $<
$(B)/zangband/angband.dll: $(call objs,zangtk,$(LIBZANGTK_SRCS) main-tnb.c) $(call objs,zangband,$(LIBZANGBAND_SRCS)) $(B)/libcommon.dll.a $(B)/libmisc.a $(B)/libdbwin.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^ $(TCL_DLL) $(TK_DLL)
zang: $(B)/zangband/angband.dll
	mkdir -p $(DIST)/variant/ZAngbandTk
	cp -r ZAngbandTk/lib ZAngbandTk/tk ZAngbandTk/ReadMe $(DIST)/variant/ZAngbandTk/
	cp $(B)/zangband/angband.dll $(DIST)/variant/ZAngbandTk/

# common2002.dll -> dist/common2002.dll (for KAngbandTk and OAngbandTk)
COMMONTK2002 := OmnibandTk2002
COMMON2002_FLAGS := $(BASE) -DBUILD_icon_dll -DZLIB_LIB_SH_NAME=\"zlib.dll\" -I$(COMMONTK2002)/src/common-dll -I$(COMMONTK2002)/src/misc $(DBWIN_INC) $(TCL_INC) $(TK_INC)
COMMON2002_SRCS := cmdinfo-dll.c icon-dll.c map-dll.c memory-dll.c plat-dll.c qebind-dll.c struct-dll.c TclTk-dll.c util-dll.c widget1-dll.c widget2-dll.c

$(B)/common2002/%.o: $(COMMONTK2002)/src/common-dll/%.c
	mkdir -p $(B)/common2002 && $(CC) -c $(COMMON2002_FLAGS) -o $@ $<
$(B)/common2002.dll: $(call objs,common2002,$(COMMON2002_SRCS)) $(B)/libmisc.a $(B)/libdbwin.a
	$(CC) $(LDFLAGS_DLL) -Wl,--out-implib,$(B)/libcommon2002.dll.a -o $@ $^ $(TCL_DLL) $(TK_DLL)
$(B)/libcommon2002.dll.a: $(B)/common2002.dll

# KAngbandTk -> build/kangband/angband.dll
KANG_FLAGS := $(BASE) -DKANGBANDTK -DTNB_BACKUP -DTNB_SQUELCH -IKAngbandTk/src -I$(COMMONTK2002)/src/common -I$(COMMONTK2002)/src/misc -I$(COMMONTK2002)/src/common-dll $(DBWIN_INC) $(TCL_INC) $(TK_INC)
LIBKANGBAND_SRCS := birth.c bldg.c cave.c cmd1.c cmd2.c cmd3.c cmd4.c cmd5.c cmd6.c dungeon.c files.c generate.c init1.c init2.c init3.c load2.c melee1.c melee2.c melee3.c monster1.c monster2.c object1.c object2.c randart.c save.c spells1.c spells2.c spells3.c store.c tables.c util.c variable.c wizard1.c wizard2.c xtra1.c xtra2.c z-form.c z-rand.c z-term.c z-util.c z-virt.c
LIBKANGTK_SRCS := bind.c birth-tnb.c canv-widget.c const.c debug.c describe.c file_character.c icon1.c icon2.c interp1.c interp2.c map.c mon_memory.c plat.c r_info.c savefile.c setting.c sound.c struct.c town.c util-tnb.c widget.c widget-iso.c wor.c treectrl.c

$(B)/kangband/%.o: KAngbandTk/src/%.c
	mkdir -p $(B)/kangband && $(CC) -c $(KANG_FLAGS) -o $@ $<
$(B)/kangtk/%.o: $(COMMONTK2002)/src/common/%.c
	mkdir -p $(B)/kangtk && $(CC) -c $(KANG_FLAGS) -o $@ $<
$(B)/kangband/angband.dll: $(call objs,kangtk,$(LIBKANGTK_SRCS) main-tnb.c) $(call objs,kangband,$(LIBKANGBAND_SRCS)) $(B)/libcommon2002.dll.a $(B)/libmisc.a $(B)/libdbwin.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^ $(TCL_DLL) $(TK_DLL) -lcomdlg32
kang: $(B)/common2002.dll $(B)/kangband/angband.dll
	mkdir -p $(DIST)/variant/KAngbandTk
	cp $(B)/common2002.dll $(DIST)/lib/
	cp -r KAngbandTk/lib KAngbandTk/tk $(DIST)/variant/KAngbandTk/
	cp $(B)/kangband/angband.dll $(DIST)/variant/KAngbandTk/

# OAngbandTk -> build/oangband/angband.dll
OANG_FLAGS := $(BASE) -DOANGBANDTK -DTNB_BACKUP -IOAngbandTk/src -I$(COMMONTK2002)/src/common -I$(COMMONTK2002)/src/misc -I$(COMMONTK2002)/src/common-dll $(DBWIN_INC) $(TCL_INC) $(TK_INC)
LIBOANGBAND_SRCS := attack.c birth.c cave.c cmd1.c cmd2.c cmd3.c cmd4.c cmd5.c cmd6.c dungeon.c files.c generate.c info.c init1.c init2.c load1.c load2.c melee1.c melee2.c monster1.c monster2.c object1.c object2.c randart.c save.c spells1.c spells2.c squelch.c store.c tables.c util.c variable.c wizard1.c wizard2.c xtra1.c xtra2.c z-form.c z-rand.c z-term.c z-util.c z-virt.c
LIBOANGTK_SRCS := bind.c birth-tnb.c canv-widget.c const.c debug.c describe.c file_character.c icon1.c icon2.c interp1.c interp2.c map.c mon_memory-o.c plat.c r_info-o.c savefile.c setting.c sound.c struct.c town.c util-tnb.c widget.c widget-iso.c wor.c treectrl.c

$(B)/oangband/%.o: OAngbandTk/src/%.c
	mkdir -p $(B)/oangband && $(CC) -c $(OANG_FLAGS) -o $@ $<
$(B)/oangtk/%.o: $(COMMONTK2002)/src/common/%.c
	mkdir -p $(B)/oangtk && $(CC) -c $(OANG_FLAGS) -o $@ $<
$(B)/oangband/angband.dll: $(call objs,oangtk,$(LIBOANGTK_SRCS) main-tnb.c) $(call objs,oangband,$(LIBOANGBAND_SRCS)) $(B)/libcommon2002.dll.a $(B)/libmisc.a $(B)/libdbwin.a
	$(CC) $(LDFLAGS_DLL) -o $@ $^ $(TCL_DLL) $(TK_DLL) -lcomdlg32
oang: $(B)/common2002.dll $(B)/oangband/angband.dll
	mkdir -p $(DIST)/variant/OAngbandTk
	cp $(B)/common2002.dll $(DIST)/lib/
	cp -r OAngbandTk/lib OAngbandTk/tk $(DIST)/variant/OAngbandTk/
	cp $(B)/oangband/angband.dll $(DIST)/variant/OAngbandTk/


$(B)/boot2002/main-boot.o: $(COMMONTK2002)/src/boot/main-boot.c
	mkdir -p $(B)/boot2002 && $(CC) -c $(BASE) -DUSE_TCL_STUBS '-DSHLIB_SUF=".dll"' -I$(COMMONTK2002)/src/misc $(DBWIN_INC) $(TCL_INC) -o $@ $<
$(B)/angband2002.exe: $(B)/boot2002/main-boot.o $(B)/boot/angband.rc.o $(B)/libmisc.a $(B)/tclstub83.a $(B)/libdbwin.a
	$(CC) $(LDFLAGS_EXE) -o $@ $^
boot2002: $(B)/angband.exe $(B)/angband2002.exe
	cp $(B)/angband.exe $(DIST)/
	cp $(B)/angband2002.exe $(DIST)/
	mkdir -p $(DIST)/CommonTk2002
	cp -r $(COMMONTK2002)/lib $(COMMONTK2002)/tk $(DIST)/CommonTk2002/
