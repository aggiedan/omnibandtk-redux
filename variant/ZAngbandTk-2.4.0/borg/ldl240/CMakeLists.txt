ADD_DEFINITIONS (
    -D${PLATFORM}
    -DZANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/ZAngbandTk-2.4.0/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl240 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl240 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl240
    zangband240_library
)

INSTALL (
	TARGETS borg_ldl240
	RUNTIME DESTINATION variant/ZAngbandTk-2.4.0/borg/ldl240
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/ZAngbandTk-2.4.0/borg/ldl240
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/ZAngbandTk-2.4.0/borg/ldl240
	COMPONENT DevBorgs
)
