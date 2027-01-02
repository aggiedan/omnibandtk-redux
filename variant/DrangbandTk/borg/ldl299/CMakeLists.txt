ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DDRANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/DrangbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl299 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl299 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl299
    drangbandtk_library
)

INSTALL (
	TARGETS borg_ldl299
	RUNTIME DESTINATION variant/DrangbandTk/borg/ldl299
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/DrangbandTk/borg/ldl299
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/DrangbandTk/borg/ldl299
	COMPONENT DevBorgs
)
