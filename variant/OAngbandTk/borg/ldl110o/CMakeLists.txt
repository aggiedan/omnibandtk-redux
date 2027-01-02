ADD_DEFINITIONS (
    -D${PLATFORM}
    -DOANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/OAngbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl110o SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl110o PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl110o
    oangband_library
)

INSTALL (
	TARGETS borg_ldl110o
	RUNTIME DESTINATION variant/OAngbandTk/borg/ldl110o
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/OAngbandTk/borg/ldl110o
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/OAngbandTk/borg/ldl110o
	COMPONENT DevBorgs
)
