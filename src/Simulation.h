#ifndef SIMULATION_H
#define SIMULATION_H

#include "TicketQueue.h"

struct SimResult {
    int agents = 0;
    int tickets = 0;
    double averageWait = 0;   // minutes between arrival and the start of service
    int longestWait = 0;
    int longestWaitId = 0;
    int longestLine = 0;      // most tickets waiting at the same time
    int firstArrival = 0;     // minutes after midnight
    int lastFinish = 0;       // when the last ticket was finished
};

// Simulates one day minute by minute. Tickets join a TicketQueue when they arrive;
// every free agent takes the ticket at the front (first come, first served).
// `day` holds the day's tickets in arrival order; it is not modified.
SimResult simulateDay(const TicketQueue& day, int agents);

#endif
