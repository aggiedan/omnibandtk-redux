ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DEASYBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/EasybandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl230 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl230 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl230
    easybandtk_library
)

INSTALL (
	TARGETS borg_ldl230
	RUNTIME DESTINATION variant/EasybandTk/borg/ldl230
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/EasybandTk/borg/ldl230
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/EasybandTk/borg/ldl230
	COMPONENT DevBorgs
)
