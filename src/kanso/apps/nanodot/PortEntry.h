// One midi2 consumer the sequencer can connect to.

#ifndef __PORTENTRY_H__
#define __PORTENTRY_H__

#include <MidiConsumer.h>
#include <stdlib.h>
#include <string.h>

struct PortEntry {
	PortEntry(const char* name, BMidiConsumer* consumer) {
		m_pszName = strdup(name != NULL ? name : "");
		m_consumer = consumer;
	}
	~PortEntry() { free(m_pszName); }

	char* m_pszName;
	BMidiConsumer* m_consumer;
};

#endif /* __PORTENTRY_H__ */
