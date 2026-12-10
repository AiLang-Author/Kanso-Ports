/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */
#ifndef _GOPHER_REQUEST_H
#define _GOPHER_REQUEST_H

#include <memory>
#include <vector>
#include <SupportDefs.h>

#include "GopherDocTypes.h"

class BDataIO;
class BUrl;
class BSocket;
class BString;
class GopherTab;

class GopherRequest
{
public:

	GopherRequest();
	GopherRequest(BString address, GopherDocType type, BString tabName);
	~GopherRequest();

	void SetSearchQuery(BString searchQuery);

	BString Address();
	BString SearchQuery();
	BString Host();
	BString TabName();
	status_t Execute();
	BString Response();
	GopherDocType Type();

	GopherTab* fHandler;


private:

	void SetTimeout(bigtime_t timeout);
	void SetUrl(const BUrl& url);

	status_t ResolveHostName();
	status_t Get();

	struct Data;
	struct GopherLink;
	std::unique_ptr<Data> fData;
	std::unique_ptr<BSocket> fSocket;
	std::vector<GopherLink> fLinks;

	char dataBuffer[1024*1024];
};

#endif // _GOPHER_REQUEST_H
