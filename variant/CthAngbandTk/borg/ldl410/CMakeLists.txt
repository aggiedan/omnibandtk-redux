ADD_DEFINITIONS (
    -D${PLATFORM}
    -DZANGBANDTK
    -DCTHANGBANDTK
    -DTNB
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/CthAngbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl410 SHARED
    src/borg_cth.c
)

SET_TARGET_PROPERTIES (borg_ldl410 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl410
    cthangbandtk_library
)

INSTALL (
	TARGETS borg_ldl410
	RUNTIME DESTINATION variant/CthAngbandTk/borg/ldl410
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/CthAngbandTk/borg/ldl410
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/CthAngbandTk/borg/ldl410
	COMPONENT DevBorgs
)
