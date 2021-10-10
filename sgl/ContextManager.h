#pragma once
#include <map>
#include "Context.h"


class ContextManager
{
	public:
		Context* currentContext;
		std::map<int,Context*> contexts;
		int createContext(int width, int height);
		~ContextManager();

	private:
		short int _contextCounter = 0;
};

