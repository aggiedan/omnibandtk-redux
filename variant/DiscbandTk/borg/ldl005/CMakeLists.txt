ADD_DEFINITIONS (
    -D${PLATFORM}
    -DZANGBANDTK
    -DDISCBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/DiscbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl005 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl005 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl005
    discbandtk_library
)

INSTALL (
	TARGETS borg_ldl005
	RUNTIME DESTINATION variant/DiscbandTk/borg/ldl005
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/DiscbandTk/borg/ldl005
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/DiscbandTk/borg/ldl005
	COMPONENT DevBorgs
)
