ADD_SUBDIRECTORY (ldl262)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/ZAngbandTk-2.6.2/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/ZAngbandTk-2.6.2/borg
)
