#ifndef TICKET_QUEUE_H
#define TICKET_QUEUE_H

#include "Ticket.h"
#include <ostream>
#include <string>

// FIFO queue of tickets stored in a circular array.
// Position 0 is the front of the line, size()-1 is the rear.
// Besides enqueue/dequeue it supports the extra operations the help desk
// needs: look at any position, search, remove from the middle (cancel)
// and insert back at a position (undo of serve/cancel).
class TicketQueue {
public:
    explicit TicketQueue(int capacity = 1000);
    TicketQueue(const TicketQueue& other);
    TicketQueue& operator=(const TicketQueue& other);
    ~TicketQueue();

    bool isEmpty() const { return count == 0; }
    bool isFull() const { return count == cap; }
    int size() const { return count; }
    int capacity() const { return cap; }

    bool enqueue(const Ticket& t);          // add at rear; false if full
    bool dequeue(Ticket& out);              // remove front; false if empty
    bool peekFront(Ticket& out) const;      // look at front without removing
    bool peekRear(Ticket& out) const;

    const Ticket& at(int pos) const;        // 0 = front; pos must be valid
    bool removeAt(int pos, Ticket& out);    // delete from any position, keep order
    bool insertAt(int pos, const Ticket& t);// insert so the ticket ends up at pos
    bool removeRear(Ticket& out);

    int indexOfId(int id) const;            // -1 if not found
    int indexOfName(const std::string& name, int startPos = 0) const; // case-insensitive, partial match

    int totalMinutes() const;               // sum of minutes of every waiting ticket
    int minutesBefore(int pos) const;       // sum of minutes of tickets in front of pos

    void clear();
    void print(std::ostream& os) const;

private:
    Ticket* data;
    int cap;
    int front;   // physical index of position 0
    int count;

    int phys(int pos) const { return (front + pos) % cap; }
};

#endif
