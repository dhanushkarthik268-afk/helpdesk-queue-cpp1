#ifndef HELP_DESK_H
#define HELP_DESK_H

#include "ActionStack.h"
#include "TicketQueue.h"

#include <string>
#include <vector>

// The help desk itself: the waiting line (queue), the undo history (stack),
// the list of tickets served today and the next ticket id.
class HelpDesk {
public:
    explicit HelpDesk(int capacity = 1000);

    // F2: add returns the new ticket id, or -1 if the line is full.
    int add(const std::string& name, const std::string& category, int minutes, int arrival = -1);
    bool serve(Ticket& served);

    // F4: position is 1-based (1 = next to be served); wait = minutes of work in front of it.
    bool searchId(int id, int& position, int& wait) const;
    std::vector<int> searchName(const std::string& name) const;   // 1-based positions of all matches

    // F5: remove a ticket from anywhere in the line, keeping the others in order.
    bool cancel(int id, Ticket& cancelled, int& position);

    // F6: reverse the most recent add, serve or cancel.
    bool undo(std::string& description);

    // F7
    bool load(const std::string& path, std::string& message);
    bool save(const std::string& path, std::string& message) const;

    const TicketQueue& line() const { return queue; }
    const std::vector<Ticket>& servedToday() const { return served; }
    int undoDepth() const { return history.size(); }
    int nextTicketId() const { return nextId; }
    bool lastActionRecorded() const { return lastRecorded; }

private:
    TicketQueue queue;
    ActionStack history;
    std::vector<Ticket> served;
    int nextId = 1;
    bool lastRecorded = true;

    void record(ActionType type, const Ticket& t, int position);
};

#endif
