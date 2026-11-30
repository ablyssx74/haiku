// SnakeTrackerIconRestore: run by the package's pre-uninstall script when the last of hDesktop and SnakeTracker is removed. With an icon
// theme applied, the user's own icons are put back ("My icons"), as nothing would be left to change them with.
#include <Application.h>
#include <string.h>
#include <syslog.h>
#include <unistd.h>

#include "SnakeIconTheme.h"

int
main()
{
	if (IconThemes::Current().Length() == 0)
		return 0;
	// (the package service waits for this: never for ever)
	alarm(90);
	BApplication app("application/x-vnd.snaketracker-iconrestore");
	int failed = 0;
	const status_t result = IconThemes::Apply("", &failed);
	syslog(LOG_INFO, "SnakeTrackerIconRestore: own icons put back: %s, %d icons could not be written\n", strerror(result), failed);
	return result == B_OK ? 0 : 1;
}
