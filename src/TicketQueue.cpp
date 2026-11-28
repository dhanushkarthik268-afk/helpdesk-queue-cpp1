#include "TicketQueue.h"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <stdexcept>

TicketQueue::TicketQueue(int capacity)
    : data(nullptr), cap(capacity), front(0), count(0) {
    if (cap < 1) cap = 1;
    data = new Ticket[cap];
}

TicketQueue::TicketQueue(const TicketQueue& other)
    : data(new Ticket[other.cap]), cap(other.cap), front(0), count(0) {
    for (int i = 0; i < other.count; ++i) data[i] = other.at(i);
    count = other.count;
}

TicketQueue& TicketQueue::operator=(const TicketQueue& other) {
    if (this == &other) return *this;
    Ticket* fresh = new Ticket[other.cap];
    for (int i = 0; i < other.count; ++i) fresh[i] = other.at(i);
    delete[] data;
    data = fresh;
    cap = other.cap;
    front = 0;
    count = other.count;
    return *this;
}

TicketQueue::~TicketQueue() { delete[] data; }

bool TicketQueue::enqueue(const Ticket& t) {
    if (isFull()) return false;
    data[phys(count)] = t;
    ++count;
    return true;
}

bool TicketQueue::dequeue(Ticket& out) {
    if (isEmpty()) return false;
    out = data[front];
    front = (front + 1) % cap;
    --count;
    return true;
}

bool TicketQueue::peekFront(Ticket& out) const {
    if (isEmpty()) return false;
    out = data[front];
    return true;
}

bool TicketQueue::peekRear(Ticket& out) const {
    if (isEmpty()) return false;
    out = data[phys(count - 1)];
    return true;
}

const Ticket& TicketQueue::at(int pos) const {
    if (pos < 0 || pos >= count) throw std::out_of_range("TicketQueue::at");
    return data[phys(pos)];
}

bool TicketQueue::removeAt(int pos, Ticket& out) {
    if (pos < 0 || pos >= count) return false;
    out = data[phys(pos)];
    if (pos == 0) {                       // front: just move the front index
        front = (front + 1) % cap;
    } else {                              // shift the tickets behind it one step forward
        for (int i = pos; i < count - 1; ++i) data[phys(i)] = data[phys(i + 1)];
    }
    --count;
    return true;
}

bool TicketQueue::insertAt(int pos, const Ticket& t) {
    if (isFull() || pos < 0 || pos > count) return false;
    if (pos == 0) {                       // front: move the front index back one slot
        front = (front - 1 + cap) % cap;
        data[front] = t;
    } else {                              // shift the tickets from pos one step back
        for (int i = count; i > pos; --i) data[phys(i)] = data[phys(i - 1)];
        data[phys(pos)] = t;
    }
    ++count;
    return true;
}

bool TicketQueue::removeRear(Ticket& out) {
    if (isEmpty()) return false;
    out = data[phys(count - 1)];
    --count;
    return true;
}

int TicketQueue::indexOfId(int id) const {
    for (int i = 0; i < count; ++i)
        if (data[phys(i)].id == id) return i;
    return -1;
}

static std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

int TicketQueue::indexOfName(const std::string& name, int startPos) const {
    std::string key = lower(name);
    if (key.empty()) return -1;
    for (int i = std::max(0, startPos); i < count; ++i)
        if (lower(data[phys(i)].name).find(key) != std::string::npos) return i;
    return -1;
}

int TicketQueue::totalMinutes() const { return minutesBefore(count); }

int TicketQueue::minutesBefore(int pos) const {
    int sum = 0;
    for (int i = 0; i < pos && i < count; ++i) sum += data[phys(i)].minutes;
    return sum;
}

void TicketQueue::clear() {
    front = 0;
    count = 0;
}

void TicketQueue::print(std::ostream& os) const {
    if (isEmpty()) {
        os << "  (no tickets waiting)\n";
        return;
    }
    os << "  Pos  ID    Name                  Category            Min  Opened\n";
    os << "  ---  ----  --------------------  ------------------  ---  ------\n";
    for (int i = 0; i < count; ++i) {
        const Ticket& t = data[phys(i)];
        os << "  " << std::setw(3) << i + 1 << "  " << std::setw(4) << t.id << "  "
           << std::left << std::setw(20) << t.name.substr(0, 20) << "  "
           << std::setw(18) << t.category.substr(0, 18) << std::right << "  "
           << std::setw(3) << t.minutes << "  " << formatTime(t.arrival) << "\n";
    }
    os << "  " << count << " ticket(s) waiting, " << totalMinutes() << " minutes of work in total\n";
}
