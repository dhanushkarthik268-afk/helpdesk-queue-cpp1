// Unit tests for the Help Desk Ticket System. No external framework needed:
//   make test
#include "ActionStack.h"
#include "HelpDesk.h"
#include "Simulation.h"
#include "TicketQueue.h"

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

static int passed = 0, failed = 0;
#define CHECK(cond)                                                                 \
    do {                                                                            \
        if (cond) ++passed;                                                         \
        else { ++failed; std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__      \
                                   << "  " #cond "\n"; }                            \
    } while (0)

static void section(const char* name) { std::cout << "- " << name << "\n"; }

static Ticket tk(int id, int minutes = 10, int arrival = 480) {
    return Ticket(id, "Student " + std::to_string(id), "Wi-Fi", minutes, arrival);
}

static std::vector<int> ids(const TicketQueue& q) {
    std::vector<int> v;
    for (int i = 0; i < q.size(); ++i) v.push_back(q.at(i).id);
    return v;
}

static std::vector<Ticket> contents(const TicketQueue& q) {
    std::vector<Ticket> v;
    for (int i = 0; i < q.size(); ++i) v.push_back(q.at(i));
    return v;
}

// ---------------- M1: data structures ----------------

static void testQueueEmpty() {
    section("TicketQueue: empty");
    TicketQueue q(5);
    Ticket t;
    CHECK(q.isEmpty());
    CHECK(!q.isFull());
    CHECK(q.size() == 0);
    CHECK(!q.dequeue(t));
    CHECK(!q.peekFront(t));
    CHECK(!q.removeAt(0, t));
    CHECK(!q.removeRear(t));
    CHECK(q.indexOfId(1) == -1);
    CHECK(q.indexOfName("Student") == -1);
    CHECK(q.totalMinutes() == 0);
}

static void testQueueOne() {
    section("TicketQueue: one element");
    TicketQueue q(5);
    Ticket t;
    CHECK(q.enqueue(tk(1, 7)));
    CHECK(!q.isEmpty());
    CHECK(q.size() == 1);
    CHECK(q.peekFront(t) && t.id == 1);
    CHECK(q.indexOfId(1) == 0);
    CHECK(q.indexOfName("student 1") == 0);   // case-insensitive
    CHECK(q.totalMinutes() == 7);
    CHECK(q.minutesBefore(0) == 0);
    CHECK(q.dequeue(t) && t.id == 1);
    CHECK(q.isEmpty());
}

static void testQueueFull() {
    section("TicketQueue: full and wrap-around");
    TicketQueue q(3);
    Ticket t;
    CHECK(q.enqueue(tk(1)) && q.enqueue(tk(2)) && q.enqueue(tk(3)));
    CHECK(q.isFull());
    CHECK(!q.enqueue(tk(4)));                       // rejected
    CHECK(!q.insertAt(1, tk(4)));                   // rejected
    CHECK((ids(q) == std::vector<int>{1, 2, 3}));   // unchanged
    // wrap around the end of the array
    CHECK(q.dequeue(t) && t.id == 1);
    CHECK(q.dequeue(t) && t.id == 2);
    CHECK(q.enqueue(tk(4)) && q.enqueue(tk(5)));
    CHECK(q.isFull());
    CHECK((ids(q) == std::vector<int>{3, 4, 5}));
    CHECK(q.removeAt(1, t) && t.id == 4);           // middle removal across the wrap
    CHECK((ids(q) == std::vector<int>{3, 5}));
    CHECK(q.insertAt(1, tk(4)));
    CHECK((ids(q) == std::vector<int>{3, 4, 5}));
    TicketQueue copy = q;                            // deep copy
    q.dequeue(t);
    CHECK((ids(copy) == std::vector<int>{3, 4, 5}));
}

static void testQueueDeleteInsertSearch() {
    section("TicketQueue: delete, insert, search");
    TicketQueue q(10);
    for (int i = 1; i <= 5; ++i) q.enqueue(tk(i, i * 5));   // minutes 5,10,15,20,25
    Ticket t;
    CHECK(q.minutesBefore(3) == 30);                         // 5+10+15
    CHECK(q.totalMinutes() == 75);
    CHECK(q.removeAt(0, t) && t.id == 1);                   // front
    CHECK(q.removeAt(3, t) && t.id == 5);                   // rear
    CHECK(q.removeAt(1, t) && t.id == 3);                   // middle
    CHECK((ids(q) == std::vector<int>{2, 4}));
    CHECK(q.insertAt(0, tk(1)) && q.insertAt(2, tk(3)) && q.insertAt(4, tk(5)));
    CHECK((ids(q) == std::vector<int>{1, 2, 3, 4, 5}));
    CHECK(!q.removeAt(5, t) && !q.removeAt(-1, t));
    CHECK(q.indexOfId(4) == 3);
    CHECK(q.indexOfName("Student 3") == 2);
    CHECK(q.indexOfName("student", 2) == 2);                // search from a start position
}

static void testStack() {
    section("ActionStack: empty, one, full");
    ActionStack s(3);
    Action a, out;
    CHECK(s.isEmpty() && s.size() == 0);
    CHECK(!s.pop(out) && !s.peek(out));
    a.ticket = tk(1);
    CHECK(s.push(a));
    CHECK(s.size() == 1 && s.peek(out) && out.ticket.id == 1);
    a.ticket = tk(2); s.push(a);
    a.ticket = tk(3); s.push(a);
    CHECK(s.isFull());
    a.ticket = tk(4);
    CHECK(!s.push(a));                                       // rejected when full
    CHECK(s.pop(out) && out.ticket.id == 3);                // last in, first out
    CHECK(s.pop(out) && out.ticket.id == 2);
    CHECK(s.pop(out) && out.ticket.id == 1);
    CHECK(s.isEmpty());
}

// ---------------- M2: commands ----------------

static HelpDesk fiveTickets() {
    HelpDesk d;
    d.add("Ana", "Wi-Fi", 10);
    d.add("Ben", "Printer", 15);
    d.add("Cleo", "Email", 5);
    d.add("Dan", "Password reset", 4);
    d.add("Eve", "Software install", 20);
    return d;
}

static void testAddServe() {
    section("HelpDesk: add and serve");
    HelpDesk d = fiveTickets();
    CHECK(d.line().size() == 5);
    CHECK((ids(d.line()) == std::vector<int>{1, 2, 3, 4, 5}));
    Ticket t;
    CHECK(d.serve(t) && t.id == 1 && t.name == "Ana");
    CHECK(d.servedToday().size() == 1);
    CHECK(d.add("Finn", "Wi-Fi", 8) == 6);                  // ids keep counting up
    HelpDesk empty;
    CHECK(!empty.serve(t));
}

static void testSearch() {
    section("HelpDesk: search id and name");
    HelpDesk d = fiveTickets();
    int pos, wait;
    CHECK(d.searchId(4, pos, wait) && pos == 4 && wait == 30);   // 10+15+5 in front
    CHECK(d.searchId(1, pos, wait) && pos == 1 && wait == 0);
    CHECK(!d.searchId(99, pos, wait));
    CHECK((d.searchName("cleo") == std::vector<int>{3}));
    CHECK((d.searchName("e") == std::vector<int>{2, 3, 5}));     // Ben, Cleo, Eve
    CHECK(d.searchName("zzz").empty());
}

static void testCancel() {
    section("HelpDesk: cancel at front, middle and rear");
    Ticket t;
    int pos;
    HelpDesk d = fiveTickets();
    CHECK(d.cancel(1, t, pos) && pos == 1);
    CHECK((ids(d.line()) == std::vector<int>{2, 3, 4, 5}));
    CHECK(d.cancel(4, t, pos) && pos == 3);
    CHECK((ids(d.line()) == std::vector<int>{2, 3, 5}));
    CHECK(d.cancel(5, t, pos) && pos == 3);
    CHECK((ids(d.line()) == std::vector<int>{2, 3}));
    CHECK(!d.cancel(5, t, pos));                                // already gone
}

// ---------------- M3: undo and files ----------------

static void testUndoEach() {
    section("HelpDesk: undo each command");
    Ticket t;
    int pos;
    std::string msg;
    HelpDesk d = fiveTickets();
    std::vector<Ticket> before = contents(d.line());

    d.add("Finn", "Wi-Fi", 8);
    CHECK(d.undo(msg));
    CHECK(contents(d.line()) == before);
    CHECK(d.nextTicketId() == 6);                                // id given back

    d.serve(t);
    CHECK(d.undo(msg));
    CHECK(contents(d.line()) == before);
    CHECK(d.servedToday().empty());

    d.cancel(3, t, pos);                                         // middle
    CHECK(d.undo(msg));
    CHECK(contents(d.line()) == before);                         // back in its old place
    d.cancel(1, t, pos);                                         // front
    CHECK(d.undo(msg) && contents(d.line()) == before);
    d.cancel(5, t, pos);                                         // rear
    CHECK(d.undo(msg) && contents(d.line()) == before);
}

static void testThreeUndos() {
    section("HelpDesk: three undos in a row restore the earlier queue exactly");
    Ticket t;
    int pos;
    std::string msg;
    HelpDesk d = fiveTickets();
    std::vector<Ticket> before = contents(d.line());
    size_t servedBefore = d.servedToday().size();

    d.add("Finn", "Wi-Fi", 8);     // 1
    d.serve(t);                    // 2
    d.cancel(3, t, pos);           // 3
    CHECK((ids(d.line()) == std::vector<int>{2, 4, 5, 6}));
    CHECK(d.undo(msg) && d.undo(msg) && d.undo(msg));
    CHECK(contents(d.line()) == before);
    CHECK(d.servedToday().size() == servedBefore);
    CHECK(d.nextTicketId() == 6);
    CHECK(d.undoDepth() == 5);     // only the five original adds are left in the history
}

static void testUndoEmpty() {
    section("HelpDesk: undo with nothing to undo");
    HelpDesk d;
    std::string msg;
    CHECK(!d.undo(msg));
}

static void testFiles() {
    section("HelpDesk: save and load");
    HelpDesk d = fiveTickets();
    std::string msg;
    const char* path = "tests/tmp_roundtrip.csv";
    CHECK(d.save(path, msg));
    HelpDesk e;
    CHECK(e.load(path, msg));
    CHECK(contents(e.line()) == contents(d.line()));
    CHECK(e.nextTicketId() == 6);
    CHECK(e.undoDepth() == 0);
    std::remove(path);
    CHECK(!e.load("tests/does_not_exist.csv", msg));
    CHECK(e.line().size() == 5);                                // failed load leaves the line alone
}

// ---------------- M4: simulation ----------------

static void testSimulation() {
    section("Simulation: known small cases");
    TicketQueue day(10);
    day.enqueue(tk(1, 10, 480));
    day.enqueue(tk(2, 10, 480));
    day.enqueue(tk(3, 10, 480));
    SimResult one = simulateDay(day, 1);     // waits 0, 10, 20
    CHECK(one.longestWait == 20 && one.longestWaitId == 3);
    CHECK(one.averageWait == 10.0);
    CHECK(one.lastFinish == 510);
    SimResult two = simulateDay(day, 2);     // waits 0, 0, 10
    CHECK(two.longestWait == 10);
    CHECK(two.averageWait > 3.33 && two.averageWait < 3.34);
    CHECK(two.lastFinish == 500);
    CHECK(day.size() == 3);                  // input not modified

    TicketQueue spaced(10);                  // no overlap, nobody waits
    spaced.enqueue(tk(1, 5, 480));
    spaced.enqueue(tk(2, 5, 490));
    CHECK(simulateDay(spaced, 1).longestWait == 0);
}

int main() {
    testQueueEmpty();
    testQueueOne();
    testQueueFull();
    testQueueDeleteInsertSearch();
    testStack();
    testAddServe();
    testSearch();
    testCancel();
    testUndoEach();
    testThreeUndos();
    testUndoEmpty();
    testFiles();
    testSimulation();
    std::cout << "\n" << passed << " checks passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
