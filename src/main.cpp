// Help Desk Ticket System - command-line front end.
//
//   ./helpdesk                          interactive mode
//   ./helpdesk data/day1.csv            interactive, starting with a day of tickets loaded
//   ./helpdesk --simulate data/day1.csv simulate the day with 1 and 2 agents and print the results

#include "HelpDesk.h"
#include "Simulation.h"

#include <cstdio>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

static std::string trim(const std::string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == std::string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

static bool toInt(const std::string& s, int& out) {
    std::string t = trim(s);
    if (t.empty()) return false;
    for (char c : t)
        if (c < '0' || c > '9') return false;
    out = std::stoi(t);
    return true;
}

static void printHelp() {
    std::cout <<
        "Commands:\n"
        "  add <name>, <category>, <minutes>   open a new ticket at the end of the line\n"
        "  serve                               serve the ticket at the front\n"
        "  print                               show the line from front to rear\n"
        "  search id <id>                      position and estimated wait of a ticket\n"
        "  search name <name>                  same, by student name (partial match)\n"
        "  cancel <id>                         remove a ticket from the line\n"
        "  undo                                reverse the last add, serve or cancel\n"
        "  load <file.csv>                     load a day of tickets\n"
        "  save <file.csv>                     save the waiting tickets\n"
        "  simulate [agents]                   simulate the loaded day (default: 1 and 2 agents)\n"
        "  help                                show this list\n"
        "  quit                                exit\n";
}

static void printSim(const SimResult& r) {
    std::cout << "  " << r.agents << " agent(s): " << r.tickets << " tickets, average wait "
              << std::fixed << std::setprecision(1) << r.averageWait << " min, longest wait "
              << r.longestWait << " min (ticket #" << r.longestWaitId << "), longest line "
              << r.longestLine << ", last ticket finished at " << formatTime(r.lastFinish) << "\n";
}

static void warnIfNotRecorded(const HelpDesk& desk) {
    if (!desk.lastActionRecorded())
        std::cout << "  (undo history is full: this action cannot be undone)\n";
}

static void runCommand(HelpDesk& desk, const std::string& raw, bool& quit) {
    std::string line = trim(raw);
    if (line.empty()) return;
    std::string cmd, rest;
    size_t sp = line.find(' ');
    cmd = line.substr(0, sp);
    rest = sp == std::string::npos ? "" : trim(line.substr(sp + 1));

    if (cmd == "quit" || cmd == "exit") {
        quit = true;
    } else if (cmd == "help") {
        printHelp();
    } else if (cmd == "add") {
        std::vector<std::string> parts;
        std::stringstream ss(rest);
        std::string p;
        while (std::getline(ss, p, ',')) parts.push_back(trim(p));
        int minutes = 0;
        if (parts.size() != 3 || parts[0].empty() || parts[1].empty() || !toInt(parts[2], minutes) || minutes <= 0) {
            std::cout << "  Usage: add <name>, <category>, <minutes>   e.g. add Maria Lopez, Printer, 15\n";
            return;
        }
        int id = desk.add(parts[0], parts[1], minutes);
        if (id < 0) std::cout << "  The line is full; ticket not added.\n";
        else std::cout << "  Added ticket #" << id << " for " << parts[0] << " (" << parts[1] << ", "
                       << minutes << " min). Position " << desk.line().size() << " in line.\n";
        warnIfNotRecorded(desk);
    } else if (cmd == "serve") {
        Ticket t;
        if (!desk.serve(t)) std::cout << "  No tickets waiting.\n";
        else std::cout << "  Serving ticket #" << t.id << ": " << t.name << " - " << t.category
                       << " (" << t.minutes << " min). " << desk.line().size() << " still waiting.\n";
        warnIfNotRecorded(desk);
    } else if (cmd == "print") {
        desk.line().print(std::cout);
    } else if (cmd == "search") {
        std::string kind, key;
        size_t s2 = rest.find(' ');
        kind = rest.substr(0, s2);
        key = s2 == std::string::npos ? "" : trim(rest.substr(s2 + 1));
        if (kind == "id") {
            int id, pos, wait;
            if (!toInt(key, id)) { std::cout << "  Usage: search id <id>\n"; return; }
            if (!desk.searchId(id, pos, wait)) std::cout << "  Ticket #" << id << " is not in the line.\n";
            else std::cout << "  Ticket #" << id << " (" << desk.line().at(pos - 1).name << ") is at position "
                           << pos << " of " << desk.line().size() << ", estimated wait " << wait << " min.\n";
        } else if (kind == "name") {
            if (key.empty()) { std::cout << "  Usage: search name <name>\n"; return; }
            std::vector<int> hits = desk.searchName(key);
            if (hits.empty()) std::cout << "  No waiting ticket matches \"" << key << "\".\n";
            for (int pos : hits) {
                const Ticket& t = desk.line().at(pos - 1);
                std::cout << "  Ticket #" << t.id << " (" << t.name << ") is at position " << pos << " of "
                          << desk.line().size() << ", estimated wait " << desk.line().minutesBefore(pos - 1)
                          << " min.\n";
            }
        } else {
            std::cout << "  Usage: search id <id>  |  search name <name>\n";
        }
    } else if (cmd == "cancel") {
        int id, pos;
        Ticket t;
        if (!toInt(rest, id)) { std::cout << "  Usage: cancel <id>\n"; return; }
        if (!desk.cancel(id, t, pos)) std::cout << "  Ticket #" << id << " is not in the line.\n";
        else std::cout << "  Cancelled ticket #" << id << " (" << t.name << "), which was at position " << pos << ".\n";
        warnIfNotRecorded(desk);
    } else if (cmd == "undo") {
        std::string msg;
        if (!desk.undo(msg)) std::cout << "  Nothing to undo.\n";
        else std::cout << "  " << msg << ".\n";
    } else if (cmd == "load" || cmd == "save") {
        if (rest.empty()) { std::cout << "  Usage: " << cmd << " <file.csv>\n"; return; }
        std::string msg;
        if (cmd == "load") desk.load(rest, msg);
        else desk.save(rest, msg);
        std::cout << "  " << msg << ".\n";
    } else if (cmd == "simulate") {
        if (desk.line().isEmpty()) { std::cout << "  Load a day first (load <file.csv>).\n"; return; }
        int agents;
        if (rest.empty()) {
            printSim(simulateDay(desk.line(), 1));
            printSim(simulateDay(desk.line(), 2));
        } else if (toInt(rest, agents) && agents > 0) {
            printSim(simulateDay(desk.line(), agents));
        } else {
            std::cout << "  Usage: simulate [agents]\n";
        }
    } else {
        std::cout << "  Unknown command \"" << cmd << "\". Type help for the list.\n";
    }
}

int main(int argc, char* argv[]) {
    HelpDesk desk;
    std::string msg;

    if (argc == 3 && std::string(argv[1]) == "--simulate") {
        if (!desk.load(argv[2], msg)) {
            std::cerr << msg << "\n";
            return 1;
        }
        const TicketQueue& day = desk.line();
        std::cout << "Day: " << argv[2] << " - " << day.size() << " tickets, "
                  << day.totalMinutes() << " minutes of work, first ticket at "
                  << formatTime(day.at(0).arrival) << ", last at "
                  << formatTime(day.at(day.size() - 1).arrival) << "\n";
        for (int agents = 1; agents <= 2; ++agents) printSim(simulateDay(day, agents));
        return 0;
    }

    std::cout << "Help Desk Ticket System. Type help for commands.\n";
    if (argc == 2) {
        desk.load(argv[1], msg);
        std::cout << "  " << msg << ".\n";
    }
    bool quit = false;
    std::string line;
    while (!quit) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        runCommand(desk, line, quit);
    }
    std::cout << "Bye.\n";
    return 0;
}
