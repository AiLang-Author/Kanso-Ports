// NanoDotApp.cpp (nanodot)
// e.moon apr98

#include <stdio.h>
#include <Application.h>
#include <MidiRoster.h>
#include "NanoDotApp.h"
#include "NanoDotWindow.h"
#include "NanoError.h"

int main() {
	NanoDotApp app;
	app.Run();
	return 0;
}

//---------------------------------------------------------------//

// c'tor: starts app by adding an initial window:
NanoDotApp::NanoDotApp() :
	BApplication("application/x-vnd.eamoon-nanodot-r1") {

	enumeratePorts();

	// add first window:
	addWindow(new NanoDotWindow());
}

// d'tor:
// - delete Midi synth object if necessary:
NanoDotApp::~NanoDotApp() {
	// delete ports:
	for(int nCount = 0; nCount < m_portList.CountItems(); nCount++) {
		PortEntry* pCur = (PortEntry*)m_portList.ItemAt(nCount);
		if (pCur->m_consumer != NULL)
			pCur->m_consumer->Release();
		delete pCur;
	}
}

// adds a window to the internal window-list:
void NanoDotApp::addWindow(NanoDotWindow* pWnd) {
	m_windowList.AddItem(pWnd);
}

// removes the given window; if no more exist, quits:
void NanoDotApp::removeWindow(NanoDotWindow* pWnd) {

	// remove; bail if unsuccessful:
	if(!m_windowList.RemoveItem(pWnd))
		NanoError("NanoDotApp::removeWindow(): window not in list!").displayAndQuit();

	// if that was the last window, kill myself:
	if(m_windowList.CountItems() == 0)		
		PostMessage(B_QUIT_REQUESTED);
}

//---------------------------------------------------------------//

// Consumers already published on the midi2 roster. There is no
// separate softsynth object; a synth shows up here if it is a consumer.
void NanoDotApp::enumeratePorts() {
	int32 id = 0;
	while (BMidiConsumer* consumer = BMidiRoster::NextConsumer(&id))
		m_portList.AddItem(new PortEntry(consumer->Name(), consumer));
}


// END -- NanoDotApp.cpp --