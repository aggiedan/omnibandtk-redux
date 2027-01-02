ADD_DEFINITIONS (
    -D${PLATFORM}
    -DZANGBANDTK
    -DGUMBANDTK
    -DTNB
    -DALLOW_SOUND
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/GumbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl232 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl232 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl232
    gumbandtk_library
)

INSTALL (
	TARGETS borg_ldl232
	RUNTIME DESTINATION variant/GumbandTk/borg/ldl232
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/GumbandTk/borg/ldl232
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/GumbandTk/borg/ldl232
	COMPONENT DevBorgs
)
