/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <TabView.h>

#include <MenuItem.h>
#include <Window.h>
#include <GroupLayout.h>

#include "GopherDocTypes.h"

class Listener;
class GopherRequest;
class GopherTab;
class BTab;
class BStringView;
class BMessage;

class MainWindow : public BWindow
{
public:
							MainWindow();
	virtual					~MainWindow();

	virtual void			MessageReceived(BMessage* msg);
	virtual void			FrameResized(float width, float height);

private:

	BMenuBar*		_BuildMenu();
	void			_BuildTabView();

	void			_BuildNewTab();
	GopherTab*		_GetActiveTab();
	void			_DispatchByTabName(BMessage* message, BString tabName);

	BTabView*		fTabView;
};

#endif
