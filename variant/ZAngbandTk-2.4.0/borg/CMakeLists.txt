ADD_SUBDIRECTORY (ldl240)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/ZAngbandTk-2.4.0/borg
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/ZAngbandTk-2.4.0/borg
)
