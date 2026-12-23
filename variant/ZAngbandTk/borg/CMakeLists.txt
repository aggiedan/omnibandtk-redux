ADD_SUBDIRECTORY (ldl262)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/ZAngbandTk/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/ZAngbandTk/borg
)
