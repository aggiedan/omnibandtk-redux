ADD_SUBDIRECTORY (ldl262)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/ZAngbandTk-2.6.2/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/ZAngbandTk-2.6.2/borg
	COMPONENT DevBorgs
)
