#include "ContextManager.h"

int ContextManager::createContext(int width, int height)
{
	int id = this->_contextCounter;
	Context* newContext;
	try {
		newContext = new Context(id, width, height);
	}
	catch(const std::exception& e) {
		return -1;
	}
	this->contexts[id] = newContext;
	this->_contextCounter++;
	return id;
}

ContextManager::ContextManager(void) {
}

ContextManager::~ContextManager(void) {
	for (auto& context : this->contexts) {
		delete context.second;
	}
}
