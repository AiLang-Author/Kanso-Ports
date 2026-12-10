/*
 * Copyright 2026, Matt Lacey 
 * All rights reserved. Distributed under the terms of the MIT license.
 */
#ifndef APP_H
#define APP_H


#include <Application.h>

class MainWindow;

class App : public BApplication
{
public:
							App();
	virtual					~App();

	virtual void			AboutRequested();
	virtual void			MessageReceived(BMessage* message);

private:

	MainWindow*				_mainWindow;
};

#endif // APP_H

