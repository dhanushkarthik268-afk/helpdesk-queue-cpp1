# helpdesk-queue-cpp

A help desk ticket system for a university IT office, written in C++17 on top of a hand-built **queue** and **stack** (no `std::queue` or `std::stack`).

## The problem

A university IT help desk receives requests all day: password resets, broken printers, Wi-Fi problems. The system has to:

- serve tickets **in arrival order**,
- let an agent **undo** their last action,
- let the manager **search**, **cancel** and **print** tickets at any time,
- **load** a day of tickets from a CSV file and **save** the line at closing time,
- and answer a staffing question: **how long do students wait with 1 agent, and with 2?**

## Class design

| Class | Structure | Role |
|---|---|---|
| `Ticket` | plain class | id, student name, category, minutes needed, arrival time |
| `TicketQueue` | **circular array** (FIFO) | the waiting line |
| `ActionStack` | **array stack** (LIFO) | the undo history (`Action` = type + ticket + old position) |
| `HelpDesk` | uses both | the commands, CSV files and the list of tickets served today |
| `simulateDay` | uses `TicketQueue` | minute-by-minute simulation with N agents |

```
            add (enqueue at rear)                 serve (dequeue at front)
  new ticket ─────────────►  [ rear ... ... ... front ]  ─────────────► agent
                                   TicketQueue
                         cancel = removeAt(pos), order kept

  every add / serve / cancel ──push──►  [ Action | Action | Action ]  ──pop──► undo
                                              ActionStack (top on the right)
```

**Which operation uses which structure**

| Operation | Queue | Stack |
|---|---|---|
| `add` | `enqueue` at the rear | `push` an *Add* action |
| `serve` | `dequeue` from the front | `push` a *Serve* action |
| `print` | walk from front to rear, sum the minutes | |
| `search id` / `search name` | linear scan; wait = sum of minutes in front | |
| `cancel` | `removeAt(pos)`; the tickets behind it shift forward, so the order is kept | `push` a *Cancel* action with the old position |
| `undo` | reverses the change: *Add* → `removeRear`, *Serve* → `insertAt(0)`, *Cancel* → `insertAt(oldPos)` | `pop` the last action |
| `load` / `save` | rebuilt from / written to CSV in line order | `load` clears the history (a new day) |
| simulation | arrivals `enqueue`, free agents `dequeue` | |

**Why a circular array?** `enqueue` and `dequeue` only move the `rear`/`front` indexes, so both are O(1) and no space at the start of the array is wasted. Cancelling from the middle is O(n) because the tickets behind it have to shift up one place, which is the price of keeping the line in order. Cancelling at the front is O(1).

**Why a stack for undo?** Undo must reverse the *most recent* action first, which is exactly last-in, first-out. Each `Action` stores the ticket and its old position, so a cancelled ticket goes back to the exact place it left, and a served ticket goes back to the front. Undoing an add also gives its ticket id back.

Both structures have a fixed capacity (1000 by default). `enqueue` and `push` return `false` when full, and the program reports it instead of crashing.

## Project structure

```
helpdesk-queue-cpp/
├── src/
│   ├── Ticket.h / Ticket.cpp             ticket class, HH:MM helpers
│   ├── TicketQueue.h / TicketQueue.cpp   circular-array queue
│   ├── ActionStack.h / ActionStack.cpp   array stack of undo actions
│   ├── HelpDesk.h / HelpDesk.cpp         commands, undo, CSV load/save
│   ├── Simulation.h / Simulation.cpp     day simulation with N agents
│   └── main.cpp                          command-line interface
├── tests/
│   └── test_main.cpp                     unit tests (108 checks)
├── data/
│   └── day1.csv                          a sample day of tickets
├── Makefile
└── README.md
```

## Build and run

Requires a C++17 compiler (g++ or clang++). On Windows, use WSL or MinGW.

```bash
make                                   # builds ./helpdesk
./helpdesk                             # interactive, empty line
./helpdesk data/day1.csv               # interactive, starting with the sample day loaded
./helpdesk --simulate data/day1.csv    # M4: average and longest wait for 1 and 2 agents
make test                              # unit tests
```

Without `make`:

```bash
g++ -std=c++17 -O2 -o helpdesk src/*.cpp
g++ -std=c++17 -O2 -Isrc -o tests/run_tests src/Ticket.cpp src/TicketQueue.cpp src/ActionStack.cpp src/HelpDesk.cpp src/Simulation.cpp tests/test_main.cpp
```

### Commands

| Command | Example |
|---|---|
| `add <name>, <category>, <minutes>` | `add Maria Lopez, Printer, 15` |
| `serve` | |
| `print` | |
| `search id <id>` | `search id 3` |
| `search name <name>` (case-insensitive, partial) | `search name lopez` |
| `cancel <id>` | `cancel 2` |
| `undo` | |
| `load <file.csv>` / `save <file.csv>` | `save data/closing.csv` |
| `simulate [agents]` | `simulate` or `simulate 3` |
| `help`, `quit` | |

### CSV format

```
id,arrival,name,category,minutes
1,08:08,Pedro Haddad,Wi-Fi,8
2,08:39,Zoe Costa,Email,9
```

`arrival` is the time the ticket was opened (HH:MM). Lines must be in arrival order. Lines that don't parse are skipped and counted. Names and categories cannot contain commas.

## Sample session

```
Help Desk Ticket System. Type help for commands.
> add Maria Lopez, Printer, 15
  Added ticket #1 for Maria Lopez (Printer, 15 min). Position 1 in line.
> add Tom Becker, Password reset, 5
  Added ticket #2 for Tom Becker (Password reset, 5 min). Position 2 in line.
> add Aisha Rahman, Wi-Fi, 12
  Added ticket #3 for Aisha Rahman (Wi-Fi, 12 min). Position 3 in line.
> add Jonah Kim, Email, 8
  Added ticket #4 for Jonah Kim (Email, 8 min). Position 4 in line.
> print
  Pos  ID    Name                  Category            Min  Opened
  ---  ----  --------------------  ------------------  ---  ------
    1     1  Maria Lopez           Printer              15  08:00
    2     2  Tom Becker            Password reset        5  08:00
    3     3  Aisha Rahman          Wi-Fi                12  08:00
    4     4  Jonah Kim             Email                 8  08:00
  4 ticket(s) waiting, 40 minutes of work in total
> search id 3
  Ticket #3 (Aisha Rahman) is at position 3 of 4, estimated wait 20 min.
> search name jonah
  Ticket #4 (Jonah Kim) is at position 4 of 4, estimated wait 32 min.
> cancel 2
  Cancelled ticket #2 (Tom Becker), which was at position 2.
> print
  Pos  ID    Name                  Category            Min  Opened
  ---  ----  --------------------  ------------------  ---  ------
    1     1  Maria Lopez           Printer              15  08:00
    2     3  Aisha Rahman          Wi-Fi                12  08:00
    3     4  Jonah Kim             Email                 8  08:00
  3 ticket(s) waiting, 35 minutes of work in total
> serve
  Serving ticket #1: Maria Lopez - Printer (15 min). 2 still waiting.
> undo
  Undid serve: ticket #1 (Maria Lopez) is back at the front.
> undo
  Undid cancel: ticket #2 (Tom Becker) is back at position 2.
> undo
  Undid add: removed ticket #4 (Jonah Kim).
> print
  Pos  ID    Name                  Category            Min  Opened
  ---  ----  --------------------  ------------------  ---  ------
    1     1  Maria Lopez           Printer              15  08:00
    2     2  Tom Becker            Password reset        5  08:00
    3     3  Aisha Rahman          Wi-Fi                12  08:00
  3 ticket(s) waiting, 32 minutes of work in total
> save data/closing.csv
  Saved 3 waiting ticket(s) to data/closing.csv.
> load data/day1.csv
  Loaded 59 ticket(s) from data/day1.csv.
> search name okafor
  Ticket #6 (Fatima Okafor) is at position 6 of 59, estimated wait 39 min.
  Ticket #24 (Fatima Okafor) is at position 24 of 59, estimated wait 267 min.
> simulate
  1 agent(s): 59 tickets, average wait 123.6 min, longest wait 211 min (ticket #54), longest line 19, last ticket finished at 20:08
  2 agent(s): 59 tickets, average wait 4.0 min, longest wait 22 min (ticket #34), longest line 5, last ticket finished at 17:12
> quit
Bye.
```

The three `undo`s in a row reverse the serve, the cancel (Tom goes back to position 2, not the end) and the last add, so the line returns to exactly what it was before those actions.

## M4: Simulation of one day

**Data:** `data/day1.csv` holds one day of 59 tickets opened between 08:08 and 16:50, with 697 minutes of work in total:

| Category | Tickets | Average minutes |
|---|---|---|
| Wi-Fi | 18 | 12.2 |
| Printer | 12 | 13.2 |
| Email | 9 | 8.8 |
| Password reset | 8 | 5.6 |
| Account locked | 5 | 5.4 |
| Software install | 4 | 21.2 |
| Laptop repair | 3 | 27.3 |

**Method:** the clock runs one minute at a time from the first arrival. Each minute, tickets that have arrived are enqueued at the rear, and every free agent dequeues the ticket at the front (first come, first served) and is busy for that ticket's minutes. A ticket's wait is the time from when it was opened to when an agent starts on it. Run it with `./helpdesk --simulate data/day1.csv`.

**Results:**

| Agents | Average wait | Longest wait | Longest line | Last ticket finished |
|---|---|---|---|---|
| 1 | **123.6 min** | **211 min** (ticket #54) | 19 tickets | 20:08 |
| 2 | **4.0 min** | **22 min** (ticket #34) | 5 tickets | 17:12 |

**What it means:** one agent is not enough. The day contains 697 minutes of work, but the desk is open about 520 minutes (08:08 to 16:50), so a single agent falls further behind all day. The line peaks at 19 students, the average student waits over two hours, and the last ticket isn't finished until 20:08. With two agents, the combined capacity is well above the demand: the average wait drops about 30 times to 4 minutes, nobody waits more than 22 minutes, and everything is done by 17:12. For a day like this, the help desk needs two agents.

## Tests

`make test` runs 108 checks covering the milestone checkpoints:

- **M1:** `TicketQueue` and `ActionStack` when **empty**, with **one element** and when **full** (including wrap-around in the circular array and rejected inserts)
- **M2:** add, serve, search (position and wait), and **cancel at the front, middle and rear** with the order of the others unchanged
- **M3:** undo of each command, **three undos in a row restoring the earlier queue exactly**, undo with an empty history, save/load round trip
- **M4:** the simulation on small cases with known answers (1 and 2 agents)

```
- TicketQueue: empty
- TicketQueue: one element
- TicketQueue: full and wrap-around
- TicketQueue: delete, insert, search
- ActionStack: empty, one, full
- HelpDesk: add and serve
- HelpDesk: search id and name
- HelpDesk: cancel at front, middle and rear
- HelpDesk: undo each command
- HelpDesk: three undos in a row restore the earlier queue exactly
- HelpDesk: undo with nothing to undo
- HelpDesk: save and load
- Simulation: known small cases

108 checks passed, 0 failed
```

## Milestones

| Milestone | Status | Where |
|---|---|---|
| M1 Data structures | done | `src/Ticket.*`, `src/TicketQueue.*`, `src/ActionStack.*`, tests |
| M2 Commands | done | `src/HelpDesk.*`, `src/main.cpp` |
| M3 Undo and files | done | `HelpDesk::undo`, `HelpDesk::load/save` |
| M4 Simulation and publish | done | `src/Simulation.*`, `data/day1.csv`, this README |
