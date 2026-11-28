#ifndef TICKET_H
#define TICKET_H

#include <string>

// One help desk request.
// arrival is the time the ticket was opened, in minutes after midnight
// (used by the day simulation; 8:30 AM = 510).
class Ticket {
public:
    int id = 0;
    std::string name;
    std::string category;
    int minutes = 0;
    int arrival = 0;

    Ticket() = default;
    Ticket(int id, const std::string& name, const std::string& category, int minutes, int arrival = 0)
        : id(id), name(name), category(category), minutes(minutes), arrival(arrival) {}

    bool operator==(const Ticket& o) const {
        return id == o.id && name == o.name && category == o.category &&
               minutes == o.minutes && arrival == o.arrival;
    }
};

// "08:05" <-> 485
std::string formatTime(int minutesAfterMidnight);
bool parseTime(const std::string& text, int& minutesAfterMidnight);

#endif
