#include "ContextManager.h"

int ContextManager::createContext(int width, int height) {
  int id = _contextCounter;
  Context *newContext;
  try {
    newContext = new Context(id, width, height);
  } catch (const std::exception &e) {
    return -1;
  }
  contexts[id] = newContext;
  _contextCounter++;
  return id;
}

ContextManager::~ContextManager(void) {
  for (auto &context : contexts) {
    delete context.second;
  }
}
