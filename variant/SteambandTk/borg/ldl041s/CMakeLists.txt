ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DSTEAMBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/SteambandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl041s SHARED
    src/borg_steam.c
)

SET_TARGET_PROPERTIES (borg_ldl041s PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl041s
    steambandtk_library
)

INSTALL (
	TARGETS borg_ldl041s
	RUNTIME DESTINATION variant/SteambandTk/borg/ldl041s
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/SteambandTk/borg/ldl041s
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/SteambandTk/borg/ldl041s
	COMPONENT DevBorgs
)
