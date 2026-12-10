/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the included license.
 */
#ifndef _CONTENTVIEW_H
#define _CONTENTVIEW_H


#include <SupportDefs.h>
#include <View.h>

class GopherRequest;

class ContentView : public BView {
public:
	ContentView();
	~ContentView();

	void Build(GopherRequest *req);

private:

	void _RemoveAllChildren();
};

#endif