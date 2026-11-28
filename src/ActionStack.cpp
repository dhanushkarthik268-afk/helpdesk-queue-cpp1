#include "ActionStack.h"

ActionStack::ActionStack(int capacity) : data(nullptr), cap(capacity), count(0) {
    if (cap < 1) cap = 1;
    data = new Action[cap];
}

ActionStack::ActionStack(const ActionStack& other)
    : data(new Action[other.cap]), cap(other.cap), count(other.count) {
    for (int i = 0; i < count; ++i) data[i] = other.data[i];
}

ActionStack& ActionStack::operator=(const ActionStack& other) {
    if (this == &other) return *this;
    Action* fresh = new Action[other.cap];
    for (int i = 0; i < other.count; ++i) fresh[i] = other.data[i];
    delete[] data;
    data = fresh;
    cap = other.cap;
    count = other.count;
    return *this;
}

ActionStack::~ActionStack() { delete[] data; }

bool ActionStack::push(const Action& a) {
    if (isFull()) return false;
    data[count++] = a;
    return true;
}

bool ActionStack::pop(Action& out) {
    if (isEmpty()) return false;
    out = data[--count];
    return true;
}

bool ActionStack::peek(Action& out) const {
    if (isEmpty()) return false;
    out = data[count - 1];
    return true;
}
