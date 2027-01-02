ADD_DEFINITIONS (
    -D${PLATFORM}
    -DKANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/KAngbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl293k SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl293k PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl293k
    kangband_library
)

INSTALL (
	TARGETS borg_ldl293k
	RUNTIME DESTINATION variant/KAngbandTk/borg/ldl293k
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/KAngbandTk/borg/ldl293k
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/KAngbandTk/borg/ldl293k
	COMPONENT DevBorgs
)
