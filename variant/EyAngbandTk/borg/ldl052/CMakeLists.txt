ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DEYANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/EyAngbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl052 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl052 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl052
    eyangbandtk_library
)

INSTALL (
	TARGETS borg_ldl052
	RUNTIME DESTINATION variant/EyAngbandTk/borg/ldl052
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/EyAngbandTk/borg/ldl052
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/EyAngbandTk/borg/ldl052
	COMPONENT DevBorgs
)
