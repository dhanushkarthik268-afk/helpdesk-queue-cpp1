#ifndef ACTION_STACK_H
#define ACTION_STACK_H

#include "Ticket.h"

enum class ActionType { Add, Serve, Cancel };

// What an agent did, with enough information to reverse it.
struct Action {
    ActionType type = ActionType::Add;
    Ticket ticket;      // the ticket that was added, served or cancelled
    int position = 0;   // where it was in the line (used to undo a cancel)
};

// LIFO stack of actions stored in an array. The most recent action is on top.
class ActionStack {
public:
    explicit ActionStack(int capacity = 1000);
    ActionStack(const ActionStack& other);
    ActionStack& operator=(const ActionStack& other);
    ~ActionStack();

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == cap; }
    int size() const { return count; }
    int capacity() const { return cap; }

    bool push(const Action& a);     // false if full
    bool pop(Action& out);          // false if empty
    bool peek(Action& out) const;   // look at the top without removing
    void clear() { count = 0; }

private:
    Action* data;
    int cap;
    int count;   // data[count-1] is the top
};

#endif
