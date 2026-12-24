ADD_SUBDIRECTORY (ldl130)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/PsiAngbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/PsiAngbandTk/borg
)
