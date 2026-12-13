// NanoDotApp.h (nanodot)
// e.moon apr98

#include <Application.h>
#include <List.h>
#include "NanoDotWindow.h"

#ifndef __NANODOTAPP_H__
#define __NANODOTAPP_H__

#include "PortEntry.h"

class NanoDotApp : public BApplication {

public: // METHODS
	NanoDotApp();
	~NanoDotApp();

	// signals that a window has been added:
	void addWindow(NanoDotWindow* pWnd); 
	
	// signals that a window has been removed;
	// if this was the last window, the application
	// should quit:
	void removeWindow(NanoDotWindow* pWnd);
	
	// returns all MIDI consumers found:
	BList* /* of PortEntry */ getPortList() { return &m_portList; }

protected:
	// build a list of midi2 consumers
	void enumeratePorts();

private:
	BList m_windowList;
	BList /* of PortEntry */ m_portList;

};

#endif /* __NANODOTAPP_H__ */
