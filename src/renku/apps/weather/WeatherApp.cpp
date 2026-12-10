#include <Application.h>

#include "WeatherWindow.h"

class WeatherApp : public BApplication {
public:
	WeatherApp()
		:
		BApplication("application/x-vnd.renku-Weather")
	{
		(new WeatherWindow())->Show();
	}
};

int
main()
{
	WeatherApp app;
	app.Run();
	return 0;
}
