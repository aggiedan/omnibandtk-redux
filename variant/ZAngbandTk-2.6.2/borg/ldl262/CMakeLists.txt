ADD_DEFINITIONS (
    -D${PLATFORM}
    -DZANGBANDTK
    -DZANGBAND_262
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/ZAngbandTk-2.6.2/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl262 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl262 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl262
    zangband262_library
)

INSTALL (
	TARGETS borg_ldl262
	RUNTIME DESTINATION variant/ZAngbandTk-2.6.2/borg/ldl262
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/ZAngbandTk-2.6.2/borg/ldl262
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/ZAngbandTk-2.6.2/borg/ldl262
	COMPONENT DevBorgs
)
