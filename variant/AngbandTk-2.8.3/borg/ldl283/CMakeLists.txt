ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DANGBANDTK283
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/AngbandTk-2.8.3/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl283 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl283 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl283
    angbandtk283_library
)

INSTALL (
	TARGETS borg_ldl283
	RUNTIME DESTINATION variant/AngbandTk-2.8.3/borg/ldl283
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/AngbandTk-2.8.3/borg/ldl283
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/AngbandTk-2.8.3/borg/ldl283
)
