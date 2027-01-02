ADD_DEFINITIONS (
    -D${PLATFORM}
    -DANGBANDTK
    -DPSIANGBANDTK
    -DBORG_BUILD
    -DBORG_TK
    -DALLOW_BORG
)

INCLUDE_DIRECTORIES (
    ${COMMONTK}/variant/PsiAngbandTk/src
    ${COMMONTK}/src/common
    ${COMMONTK}/src/common-dll
)

ADD_LIBRARY (borg_ldl130 SHARED
    src/borg_ldl.c
)

SET_TARGET_PROPERTIES (borg_ldl130 PROPERTIES
    OUTPUT_NAME borg
    PREFIX ""
)

TARGET_LINK_LIBRARIES (borg_ldl130
    psiangbandtk_library
)

INSTALL (
	TARGETS borg_ldl130
	RUNTIME DESTINATION variant/PsiAngbandTk/borg/ldl130
	COMPONENT DevBorgs
)

INSTALL (
	FILES borg.info borg.prf borg.tcl
	DESTINATION variant/PsiAngbandTk/borg/ldl130
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY data
	DESTINATION variant/PsiAngbandTk/borg/ldl130
	COMPONENT DevBorgs
)
