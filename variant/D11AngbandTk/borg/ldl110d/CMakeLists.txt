ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DD11ANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/D11AngbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl110d SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl110d PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl110d
    d11angbandtk_library
)

INSTALL (
	TARGETS borg_ldl110d
	RUNTIME DESTINATION variant/D11AngbandTk/borg/ldl110d
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/D11AngbandTk/borg/ldl110d
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/D11AngbandTk/borg/ldl110d
	COMPONENT DevBorgs
)
