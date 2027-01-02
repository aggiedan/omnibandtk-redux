ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DANIMEBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/AnimebandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl061 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl061 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl061
    animeband_library
)

INSTALL (
	TARGETS borg_ldl061
	RUNTIME DESTINATION variant/AnimebandTk/borg/ldl061
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/AnimebandTk/borg/ldl061
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/AnimebandTk/borg/ldl061
	COMPONENT DevBorgs
)
