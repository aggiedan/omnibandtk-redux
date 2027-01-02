ADD_SUBDIRECTORY (ldl110d)

INSTALL (
	FILES borg.tcl
	DESTINATION variant/D11AngbandTk/borg
	COMPONENT DevBorgs
)

INSTALL (
	DIRECTORY msgs
	DESTINATION variant/D11AngbandTk/borg
	COMPONENT DevBorgs
)
