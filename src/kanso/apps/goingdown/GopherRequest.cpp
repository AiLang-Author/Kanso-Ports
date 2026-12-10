/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */


#include "GopherRequest.h"

#include <Url.h>
#include <Socket.h>
#include <NetworkAddress.h>
#include <Alert.h>

static const BUrl kDefaultUrl = BUrl();
static const BNetworkAddress kDefaultAddr = BNetworkAddress();


#define BUFFER_SIZE (1024*1024)

struct GopherRequest::GopherLink
{
	BString selector;
};

// this pattern from the Haiku BHTTPRequest, not sure it's necessary
struct GopherRequest::Data {
	BString address = "";
	BString searchQuery = "";
	BUrl url = kDefaultUrl;
	BNetworkAddress addr = kDefaultAddr;
	GopherDocType type = SUBMENU;
	BString tab = "";
	size_t responseSize = 0;
};

GopherRequest::GopherRequest():
	fData(std::make_unique<Data>())
{}

GopherRequest::GopherRequest(BString address, GopherDocType type, BString tabName):
	fData(std::make_unique<Data>())
{
	fData->address = address;
	fData->url = BUrl(address, true);
	fData->type = type;
	fData->tab = tabName;
}

GopherRequest::~GopherRequest()
{
}


status_t
GopherRequest::Execute()
{
	status_t status = ResolveHostName();

	if (status != B_OK)
	{
		return status;
	}

	return Get();
}

GopherDocType
GopherRequest::Type()
{
	return fData->type;
}

BString
GopherRequest::Address()
{
	return fData->address;
}

void
GopherRequest::SetSearchQuery(BString searchQuery)
{
	fData->searchQuery = searchQuery;
}

BString
GopherRequest::SearchQuery()
{
	return fData->searchQuery;
}

BString
GopherRequest::Host()
{
	if(fData->url)
	{
		return fData->url.Host();
	}

	return "";
}

BString GopherRequest::TabName()
{
	return fData->tab;
}


BString
GopherRequest::Response()
{
	return BString(dataBuffer, fData->responseSize);
}

status_t
GopherRequest::ResolveHostName()
{
	if (auto status = fData->addr.SetTo(fData->url.Host(), (uint16)70); status != B_OK) {

		(new BAlert("Connection Error", "Hostname not resolved!", "Shit"))->Show();
		return status;
	}

	return B_OK;
}

status_t GopherRequest::Get()
{
	/*SendMessage(UrlEvent::HostNameResolved,
		[this](BMessage& msg) { msg.AddString(UrlEventData::HostName, fRequest.Url().Host()); });*/

	fSocket = std::make_unique<BSocket>(BSocket());

	status_t status = fSocket->Connect(fData->addr);

	if (status != B_OK)
	{
		(new BAlert("Connection Error", "Could not connect to host", "Shit"))->Show();
		return status;
	}

	BString resource = fData->url.Path();

	if(fData->searchQuery != "")
	{
		resource.Append("\t").Append(fData->searchQuery);
	}

	resource.Append("\r\n");

	fSocket->Write(resource.String(), resource.Length());
	fSocket->Flush();

	fData->responseSize = 0;

	while(fSocket->IsConnected() && fData->responseSize < (BUFFER_SIZE - 1024))
	{
		size_t read = fSocket->Read(dataBuffer + fData->responseSize, 1024);

		if(read == 0)
		{
			break;
		}

		fData->responseSize += read;
	}

	fSocket->Disconnect();

	return B_OK;
}

