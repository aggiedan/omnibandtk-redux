ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/AngbandTk-2.9.3/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

SET (SRCS_ borg1.c borg2.c borg3.c borg4.c borg5.c borg6.c borg7.c borg8.c borg9.c)
FOREACH (SRC ${SRCS_})
    LIST (APPEND SRCS src/${SRC})
ENDFOREACH (SRC)

ADD_LIBRARY (borg_ldl293 SHARED
    ${SRCS}
)

SET_TARGET_PROPERTIES (borg_ldl293 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl293
    angbandtk293_library
)

INSTALL (
	TARGETS borg_ldl293
	RUNTIME DESTINATION variant/AngbandTk-2.9.3/borg/ldl293
)

INSTALL (
	FILES borg.info borg.prf borg.tcl borg-birth.txt
	DESTINATION variant/AngbandTk-2.9.3/borg/ldl293
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/AngbandTk-2.9.3/borg/ldl293
)
