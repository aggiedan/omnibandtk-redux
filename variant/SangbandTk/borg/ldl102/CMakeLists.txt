ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DSANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/SangbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl102 SHARED
    src/borg_sang.c
)

SET_TARGET_PROPERTIES (borg_ldl102 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl102
    sangbandtk_library
)

INSTALL (
	TARGETS borg_ldl102
	RUNTIME DESTINATION variant/SangbandTk/borg/ldl102
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/SangbandTk/borg/ldl102
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/SangbandTk/borg/ldl102
	COMPONENT DevBorgs
)
