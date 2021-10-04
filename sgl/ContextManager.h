#pragma once
#include <unordered_map>
#include "Context.h"


class ContextManager
{
	public:
		Context* currentContext;
		std::unordered_map<int,Context*> contexts;
		int createContext(int width, int height);
		ContextManager();
		~ContextManager();

	private:
		short int _contextCounter = 0;
};

