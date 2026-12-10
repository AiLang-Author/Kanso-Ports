#include <Application.h>

#include "VWGetWindow.h"

class VWGetApp : public BApplication {
public:
	VWGetApp()
		:
		BApplication("application/x-vnd.renku-VWGet")
	{
		(new VWGetWindow())->Show();
	}
};

int
main()
{
	VWGetApp app;
	app.Run();
	return 0;
}
