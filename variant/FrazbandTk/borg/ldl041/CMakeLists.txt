ADD_DEFINITIONS (
    -D${PLATFORM}
    -DZANGBANDTK
    -DZANGBAND_262
    -DFRAZBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/FrazbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl041 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl041 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl041
    frazbandtk_library
)

INSTALL (
	TARGETS borg_ldl041
	RUNTIME DESTINATION variant/FrazbandTk/borg/ldl041
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/FrazbandTk/borg/ldl041
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/FrazbandTk/borg/ldl041
	COMPONENT DevBorgs
)
