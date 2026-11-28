#include "HelpDesk.h"

#include <fstream>
#include <sstream>

HelpDesk::HelpDesk(int capacity) : queue(capacity), history(capacity) {}

void HelpDesk::record(ActionType type, const Ticket& t, int position) {
    Action a;
    a.type = type;
    a.ticket = t;
    a.position = position;
    lastRecorded = history.push(a);   // false only if the undo history is full
}

int HelpDesk::add(const std::string& name, const std::string& category, int minutes, int arrival) {
    if (queue.isFull()) return -1;
    if (arrival < 0) {                // keep arrival times in order: same as the ticket in front, or 8:00
        Ticket rear;
        arrival = queue.peekRear(rear) ? rear.arrival : 8 * 60;
    }
    Ticket t(nextId, name, category, minutes, arrival);
    queue.enqueue(t);
    ++nextId;
    record(ActionType::Add, t, queue.size() - 1);
    return t.id;
}

bool HelpDesk::serve(Ticket& out) {
    if (!queue.dequeue(out)) return false;
    served.push_back(out);
    record(ActionType::Serve, out, 0);
    return true;
}

bool HelpDesk::searchId(int id, int& position, int& wait) const {
    int pos = queue.indexOfId(id);
    if (pos < 0) return false;
    position = pos + 1;
    wait = queue.minutesBefore(pos);
    return true;
}

std::vector<int> HelpDesk::searchName(const std::string& name) const {
    std::vector<int> hits;
    int pos = queue.indexOfName(name, 0);
    while (pos >= 0) {
        hits.push_back(pos + 1);
        pos = queue.indexOfName(name, pos + 1);
    }
    return hits;
}

bool HelpDesk::cancel(int id, Ticket& out, int& position) {
    int pos = queue.indexOfId(id);
    if (pos < 0) return false;
    queue.removeAt(pos, out);
    position = pos + 1;
    record(ActionType::Cancel, out, pos);
    return true;
}

bool HelpDesk::undo(std::string& description) {
    Action a;
    if (!history.pop(a)) return false;
    Ticket t;
    std::ostringstream msg;
    switch (a.type) {
        case ActionType::Add:      // the added ticket is at the rear again; take it off
            queue.removeRear(t);
            nextId = a.ticket.id;  // give its id back
            msg << "Undid add: removed ticket #" << a.ticket.id << " (" << a.ticket.name << ")";
            break;
        case ActionType::Serve:    // put the served ticket back at the front
            queue.insertAt(0, a.ticket);
            if (!served.empty()) served.pop_back();
            msg << "Undid serve: ticket #" << a.ticket.id << " (" << a.ticket.name << ") is back at the front";
            break;
        case ActionType::Cancel:   // put the cancelled ticket back where it was
            queue.insertAt(a.position, a.ticket);
            msg << "Undid cancel: ticket #" << a.ticket.id << " (" << a.ticket.name
                << ") is back at position " << a.position + 1;
            break;
    }
    description = msg.str();
    return true;
}

// ---------------- CSV files ----------------
// Format (one header line):  id,arrival,name,category,minutes
//                       e.g. 7,08:42,Priya Shah,Wi-Fi,12

static std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static bool toInt(const std::string& s, int& out) {
    if (s.empty()) return false;
    for (char c : s)
        if (c < '0' || c > '9') return false;
    out = std::stoi(s);
    return true;
}

bool HelpDesk::load(const std::string& path, std::string& message) {
    std::ifstream in(path);
    if (!in) {
        message = "Could not open " + path;
        return false;
    }
    TicketQueue fresh(queue.capacity());
    std::string line;
    int lineNo = 0, skipped = 0, maxId = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        line = trim(line);
        if (line.empty()) continue;
        if (lineNo == 1 && line.rfind("id", 0) == 0) continue;   // header

        std::vector<std::string> f;
        std::stringstream ss(line);
        std::string field;
        while (std::getline(ss, field, ',')) f.push_back(trim(field));

        Ticket t;
        if (f.size() != 5 || !toInt(f[0], t.id) || !parseTime(f[1], t.arrival) ||
            f[2].empty() || !toInt(f[4], t.minutes) || t.minutes <= 0) {
            ++skipped;
            continue;
        }
        t.name = f[2];
        t.category = f[3];
        if (!fresh.enqueue(t)) {
            message = "File has more tickets than the line can hold";
            return false;
        }
        if (t.id > maxId) maxId = t.id;
    }
    queue = fresh;
    history.clear();      // a new day starts with an empty undo history
    served.clear();
    nextId = maxId + 1;
    std::ostringstream msg;
    msg << "Loaded " << queue.size() << " ticket(s) from " << path;
    if (skipped) msg << " (skipped " << skipped << " bad line(s))";
    message = msg.str();
    return true;
}

bool HelpDesk::save(const std::string& path, std::string& message) const {
    std::ofstream out(path);
    if (!out) {
        message = "Could not write " + path;
        return false;
    }
    out << "id,arrival,name,category,minutes\n";
    for (int i = 0; i < queue.size(); ++i) {
        const Ticket& t = queue.at(i);
        out << t.id << ',' << formatTime(t.arrival) << ',' << t.name << ','
            << t.category << ',' << t.minutes << '\n';
    }
    message = "Saved " + std::to_string(queue.size()) + " waiting ticket(s) to " + path;
    return true;
}
