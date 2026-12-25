SET (d ${OmnibandTk_SOURCE_DIR}/src/common/)
SET (common_SRCS
    ${d}bind.c ${d}birth-tnb.c ${d}canv-widget.c ${d}const.c ${d}debug.c
    ${d}file_character.c ${d}icon1.c ${d}icon2.c ${d}interp1.c
    ${d}interp2.c ${d}map.c ${d}plat.c ${d}setting.c ${d}sound.c ${d}struct.c
    ${d}town.c ${d}util-tnb.c ${d}widget.c ${d}widget-iso.c ${d}wor.c ${d}treectrl.c
)

SET (d src/)
SET (variant_SRCS
    ${d}cave.c ${d}cmd-attk.c ${d}cmd-book.c ${d}cmd-item.c ${d}cmd-know.c ${d}cmd-misc.c
    ${d}cmd-util.c ${d}describe-ey.c ${d}dungeon.c ${d}effects.c ${d}files.c ${d}generate.c ${d}info.c
    ${d}init1.c ${d}init2.c ${d}load.c ${d}melee1.c ${d}melee2.c ${d}mon_memory-ey.c ${d}monster1.c
    ${d}monster2.c ${d}monster3.c ${d}object1.c ${d}object2.c ${d}object3.c ${d}powers.c
    ${d}quest.c ${d}r_info-ey.c ${d}save.c ${d}savefile-ey.c ${d}spells1.c ${d}spells2.c ${d}squelch.c ${d}store.c
    ${d}tables.c ${d}ldl-ey.c ${d}traps.c ${d}util.c ${d}variable.c ${d}wizard.c ${d}xtra1.c
    ${d}xtra2.c ${d}z-form.c ${d}z-rand.c ${d}z-term.c ${d}z-util.c ${d}z-virt.c
)

SET_PROPERTY (
    DIRECTORY
    PROPERTY COMPILE_DEFINITIONS
     ${PLATFORM}
     ANGBANDTK
     EYANGBANDTK
     ALLOW_BORG
     BORG_TK
     ${SDL_CFLAGS}
     ${TREECTRL_CFLAGS}
)

IF (CMAKE_HOST_UNIX)
	ADD_DEFINITIONS (${TCL_DEFS})
ENDIF (CMAKE_HOST_UNIX)

INCLUDE_DIRECTORIES (
    src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
    ${COMMONTK}/src/misc
    ${TREECTRL_HDRS}
    ${DBWIN_HDRS}
)

ADD_LIBRARY (eyangbandtk_library
    SHARED
    ${OmnibandTk_SOURCE_DIR}/src/common/main-tnb.c
    ${common_SRCS}
    ${variant_SRCS}
)
SET_TARGET_PROPERTIES (eyangbandtk_library
	PROPERTIES
	OUTPUT_NAME angband
	PREFIX ""
	LINK_INTERFACE_LIBRARIES ""
)


IF (MINGW OR CYGWIN)
    SET_TARGET_PROPERTIES (eyangbandtk_library PROPERTIES LINK_FLAGS "-Wl,--export-all-symbols")
ENDIF (MINGW OR CYGWIN)

TARGET_LINK_LIBRARIES (eyangbandtk_library
    common
    misc
    ${TCL_LIBRARY}
    ${TK_LIBRARY}
    ${DBWIN_LIB}
    comdlg32
)

INSTALL (
	TARGETS eyangbandtk_library
	RUNTIME DESTINATION variant/EyAngbandTk
)

ADD_SUBDIRECTORY (borg)
