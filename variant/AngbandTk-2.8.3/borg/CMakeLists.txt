ADD_SUBDIRECTORY (ldl283)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/AngbandTk-2.8.3/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/AngbandTk-2.8.3/borg
)
