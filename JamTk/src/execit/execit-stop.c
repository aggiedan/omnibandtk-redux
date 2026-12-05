/* execit-stop.c */

#include <windows.h>
#include <stdio.h>

int main(void)
{
	HANDLE hEvent;

	hEvent = OpenEvent(EVENT_MODIFY_STATE, FALSE, "EXECIT_EVENT");
	if (!hEvent)
	{
		fprintf(stderr, "could not open EXECIT_EVENT\n");
		return -1;
	}
	SetEvent(hEvent);
	CloseHandle(hEvent);

	return 0;
}
