#include "Simulation.h"

#include <vector>

SimResult simulateDay(const TicketQueue& day, int agents) {
    SimResult r;
    r.agents = agents;
    r.tickets = day.size();
    if (day.isEmpty() || agents < 1) return r;

    TicketQueue waiting(day.size());
    std::vector<int> freeAt(agents, 0);   // minute at which each agent becomes free
    int next = 0;                         // next ticket in `day` that has not arrived yet
    long long totalWait = 0;
    int done = 0;

    int t = day.at(0).arrival;
    r.firstArrival = t;
    while (done < r.tickets) {
        // 1. everyone who arrives this minute joins the end of the line
        while (next < day.size() && day.at(next).arrival <= t) {
            waiting.enqueue(day.at(next));
            ++next;
        }
        if (waiting.size() > r.longestLine) r.longestLine = waiting.size();

        // 2. every free agent calls the ticket at the front
        for (int a = 0; a < agents && !waiting.isEmpty(); ++a) {
            if (freeAt[a] > t) continue;
            Ticket tk;
            waiting.dequeue(tk);
            int wait = t - tk.arrival;
            totalWait += wait;
            if (wait > r.longestWait) {
                r.longestWait = wait;
                r.longestWaitId = tk.id;
            }
            freeAt[a] = t + tk.minutes;
            if (freeAt[a] > r.lastFinish) r.lastFinish = freeAt[a];
            ++done;
        }
        ++t;
    }
    r.averageWait = static_cast<double>(totalWait) / r.tickets;
    return r;
}
