#include <Application.h>

#include "MeltWindow.h"

class MeltApp : public BApplication {
public:
	MeltApp()
		:
		BApplication("application/x-vnd.renku-Melt")
	{
		(new MeltWindow())->Show();
	}
};

int
main()
{
	MeltApp app;
	app.Run();
	return 0;
}
