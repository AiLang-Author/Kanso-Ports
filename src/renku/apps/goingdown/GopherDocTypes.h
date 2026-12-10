/*
 * Copyright 2026, Matt Lacey
 * All rights reserved. Distributed under the terms of the MIT license.
 */
#ifndef _GOPHER_DOC_TYPES_H
#define _GOPHER_DOC_TYPES_H

enum GopherDocType
{
	TEXT = 0,
	SUBMENU = 1,
	ERROR = 3,
	SEARCH = 7,
	/*
	GIF = 'g',
	IMAGE = 'I',
	BITMAP = ':',
	*/
	HTML = 'h',
	INFO = 'i',
	NONE = 255
};

#endif