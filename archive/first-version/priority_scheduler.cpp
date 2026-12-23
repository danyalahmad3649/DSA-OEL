/*
 * ============================================================================
 *  DSA Lab 12 - Open-Ended Lab
 *  Project T3 : Priority-Based Message Scheduling
 *  Structure  : Singly linked list kept sorted by INSERTION SORT
 *  Authors    : Danyal Ahmad (25MDSWE487), Muhammad Saad (25MDSWE472)
 * ----------------------------------------------------------------------------
 *  Idea
 *  ----
 *  Packets wait in a linked list ordered by priority (10 = most urgent,
 *  1 = least urgent). Every new packet is placed with ONE step of insertion
 *  sort, so the list is always sorted and the front node is always the next
 *  packet to transmit. Packets with EQUAL priority keep FIFO order (the one
 *  that arrived first is transmitted first), because we insert a new packet
 *  AFTER every node it is not strictly better than.
 *
 *  Ordering rule ("a goes before b"):
 *      a.priority > b.priority
 *      OR (a.priority == b.priority AND a.seq < b.seq)
 *  seq is an arrival counter, so ties are resolved by arrival order.
 *
 *  Build :  g++ -O2 -std=c++17 priority_scheduler.cpp -o scheduler
 *  Run   :  scheduler            (interactive menu)
 *           scheduler --selftest (run the automated test cases only)
 *           scheduler --bench    (run the timing experiment only)
 * ============================================================================
 */
#include <iostream>
#include <iomanip>
#include <string>
#include <chrono>
#include <random>
#include <fstream>
#include <vector>      // only used to hold TEST/BENCHMARK data, never as the scheduler
#include <algorithm>   // only std::stable_sort, used as an independent oracle in tests
using namespace std;

// ----------------------------------------------------------------------------
//  Constants
// ----------------------------------------------------------------------------
const int MIN_PRIORITY     = 1;
const int MAX_PRIORITY     = 10;
const int MAX_PAYLOAD_LEN  = 60;
const int MAX_NAME_LEN     = 20;
const int DEFAULT_CAPACITY = 20;   // small on purpose so the "buffer full" case is easy to show

// ----------------------------------------------------------------------------
//  Packet : one message waiting to be transmitted
// ----------------------------------------------------------------------------
struct Packet {
    int    id;        // unique key supplied by user (or auto-assigned)
    int    priority;  // 1..10, larger = more urgent
    long   seq;       // arrival number, used to keep FIFO order for equal priorities
    string sender;
    string payload;
};

// Returns true when packet a must be transmitted BEFORE packet b.
inline bool goesBefore(const Packet& a, const Packet& b) {
    if (a.priority != b.priority) return a.priority > b.priority;
    return a.seq < b.seq;
}

// ----------------------------------------------------------------------------
//  Node of the singly linked list
// ----------------------------------------------------------------------------
struct Node {
    Packet data;
    Node*  next;
    explicit Node(const Packet& p) : data(p), next(nullptr) {}
};

enum Status { OK, FULL, DUPLICATE_ID, INVALID_INPUT };

const char* statusName(Status s) {
    switch (s) {
        case OK:            return "OK";
        case FULL:          return "BUFFER_FULL";
        case DUPLICATE_ID:  return "DUPLICATE_ID";
        default:            return "INVALID_INPUT";
    }
}

// ----------------------------------------------------------------------------
//  PriorityPacketList : the core data structure (written from scratch)
// ----------------------------------------------------------------------------
class PriorityPacketList {
private:
    Node* head;        // highest priority packet = next to transmit
    Node* tail;        // lowest priority / newest-among-lowest packet
    int   count;
    int   capacity;
    long  nextSeq;     // arrival counter

    PriorityPacketList(const PriorityPacketList&);             // non-copyable (owns raw pointers)
    PriorityPacketList& operator=(const PriorityPacketList&);

public:
    explicit PriorityPacketList(int cap = DEFAULT_CAPACITY)
        : head(nullptr), tail(nullptr), count(0), capacity(cap), nextSeq(0) {}

    ~PriorityPacketList() { clear(); }

    int  size()     const { return count; }
    int  getCap()   const { return capacity; }
    bool isEmpty()  const { return count == 0; }
    bool isFull()   const { return count >= capacity; }
    const Node* first() const { return head; }

    void clear() {
        while (head) { Node* t = head; head = head->next; delete t; }
        tail = nullptr; count = 0;
    }

    // ---- CORE ALGORITHM: one insertion-sort step ---------------------------
    // Places p at its sorted position. Returns the number of comparisons made
    // (used for the machine-independent part of the performance analysis).
    //   Case 1: list empty                       -> becomes head and tail.
    //   Case 2: p beats the head                 -> insert at front      (1 comparison)
    //   Case 3: p does not beat the tail         -> append at back       (2 comparisons)
    //   Case 4: otherwise walk until the next node is not worse than p.
    // Does NOT check capacity or duplicates; add() does that.
    long insertSorted(const Packet& p) {
        Node* n = new Node(p);
        long steps = 0;
        if (!head) {
            head = tail = n;
        } else {
            steps++;
            if (goesBefore(p, head->data)) {
                n->next = head;
                head = n;
            } else {
                steps++;
                if (!goesBefore(p, tail->data)) {
                    tail->next = n;
                    tail = n;
                } else {
                    Node* cur = head;
                    while (cur->next) {
                        steps++;
                        if (goesBefore(p, cur->next->data)) break;
                        cur = cur->next;
                    }
                    n->next = cur->next;
                    cur->next = n;
                }
            }
        }
        count++;
        return steps;
    }

    // ---- Validated public insert ------------------------------------------
    // seqOut receives the arrival number assigned to the packet.
    Status add(int id, int priority, const string& sender, const string& payload) {
        if (id <= 0)                                              return INVALID_INPUT;
        if (priority < MIN_PRIORITY || priority > MAX_PRIORITY)   return INVALID_INPUT;
        if (sender.empty()  || (int)sender.size()  > MAX_NAME_LEN)       return INVALID_INPUT;
        if (payload.empty() || (int)payload.size() > MAX_PAYLOAD_LEN)    return INVALID_INPUT;
        if (isFull())                                             return FULL;
        if (contains(id))                                         return DUPLICATE_ID;
        Packet p;
        p.id = id; p.priority = priority; p.seq = nextSeq++;
        p.sender = sender; p.payload = payload;
        insertSorted(p);
        return OK;
    }

    // ---- Transmit: remove and return the front packet  O(1) ---------------
    bool removeFront(Packet& out) {
        if (!head) return false;
        Node* t = head;
        out = t->data;
        head = head->next;
        if (!head) tail = nullptr;
        delete t;
        count--;
        return true;
    }

    bool peek(Packet& out) const {
        if (!head) return false;
        out = head->data;
        return true;
    }

    bool contains(int id) const {
        for (const Node* c = head; c; c = c->next)
            if (c->data.id == id) return true;
        return false;
    }

    // ---- Cancel a waiting packet by id  O(n) ------------------------------
    bool removeById(int id, Packet& out) {
        Node* prev = nullptr;
        Node* cur  = head;
        while (cur && cur->data.id != id) { prev = cur; cur = cur->next; }
        if (!cur) return false;
        out = cur->data;
        if (prev) prev->next = cur->next; else head = cur->next;
        if (cur == tail) tail = prev;
        delete cur;
        count--;
        return true;
    }

    // ---- Change priority: unlink, edit, re-insert. The ORIGINAL seq is kept,
    //      so a packet that returns to its old priority returns to its old place.
    Status changePriority(int id, int newPriority) {
        if (newPriority < MIN_PRIORITY || newPriority > MAX_PRIORITY) return INVALID_INPUT;
        Packet p;
        if (!removeById(id, p)) return INVALID_INPUT;
        p.priority = newPriority;
        insertSorted(p);
        return OK;
    }

    // ---- Invariant check used by the tests --------------------------------
    bool isCorrectlyOrdered() const {
        int n = 0;
        for (const Node* c = head; c; c = c->next) {
            n++;
            if (c->next && !goesBefore(c->data, c->next->data)) return false;
            if (!c->next && c != tail) return false;
        }
        return n == count;
    }

    // ---- Display -----------------------------------------------------------
    void display() const {
        if (!head) { cout << "  (queue is empty)\n"; return; }
        cout << "  Pos  ID    Pri  Sender                Message\n";
        cout << "  ---  ----  ---  --------------------  ------------------------------\n";
        int pos = 1;
        for (const Node* c = head; c; c = c->next, pos++) {
            cout << "  " << setw(3) << pos << "  " << setw(4) << c->data.id << "  "
                 << setw(3) << c->data.priority << "  " << left << setw(20) << c->data.sender
                 << right << "  " << c->data.payload << "\n";
        }
        cout << "  [" << count << "/" << capacity << " slots used]\n";
    }
};

// ----------------------------------------------------------------------------
//  Input helpers (empty / invalid input handling)
// ----------------------------------------------------------------------------
string trim(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Accepts only an optional '-' followed by 1..9 digits. Rejects "", "abc", "5x", overflow.
bool parseInt(const string& raw, int& v) {
    string s = trim(raw);
    if (s.empty()) return false;
    size_t i = (s[0] == '-') ? 1 : 0;
    if (i == s.size() || s.size() - i > 9) return false;
    for (size_t k = i; k < s.size(); k++)
        if (s[k] < '0' || s[k] > '9') return false;
    v = stoi(s);
    return true;
}

bool g_eof = false;
string ask(const string& prompt) {
    cout << prompt;
    string line;
    if (!getline(cin, line)) { g_eof = true; return ""; }
    return trim(line);
}

// ----------------------------------------------------------------------------
//  Transmission simulation (network is simulated locally on the console)
// ----------------------------------------------------------------------------
int g_transmitted = 0;
void transmitPacket(const Packet& p) {
    g_transmitted++;
    cout << "  >> TRANSMITTED #" << g_transmitted << ": [ID " << p.id << ", priority "
         << p.priority << "] from " << p.sender << " : \"" << p.payload << "\"\n";
}

// ----------------------------------------------------------------------------
//  Menu actions
// ----------------------------------------------------------------------------
int g_autoId = 1000;

void actionAdd(PriorityPacketList& q) {
    if (q.isFull()) { cout << "  ! Buffer full (" << q.getCap() << "). Transmit something first.\n"; return; }
    string s = ask("  Packet ID (blank = auto): ");
    int id;
    bool usedAuto = s.empty();
    if (usedAuto) { while (q.contains(g_autoId)) g_autoId++; id = g_autoId; }   // only consumed if the add succeeds
    else if (!parseInt(s, id) || id <= 0) { cout << "  ! Invalid ID: must be a positive number.\n"; return; }

    int pri;
    s = ask("  Priority (1-10, 10 = most urgent): ");
    if (!parseInt(s, pri)) { cout << "  ! Invalid priority: enter a whole number.\n"; return; }

    string sender  = ask("  Sender name: ");
    string payload = ask("  Message: ");

    Status st = q.add(id, pri, sender, payload);
    switch (st) {
        case OK:            if (usedAuto) g_autoId++;
                            cout << "  + Packet " << id << " queued (priority " << pri << ").\n"; break;
        case FULL:          cout << "  ! Buffer full.\n"; break;
        case DUPLICATE_ID:  cout << "  ! Duplicate ID: a waiting packet already uses " << id << ".\n"; break;
        default:
            if (pri < MIN_PRIORITY || pri > MAX_PRIORITY) cout << "  ! Priority must be between 1 and 10.\n";
            else if (sender.empty() || (int)sender.size() > MAX_NAME_LEN)   cout << "  ! Sender must be 1-" << MAX_NAME_LEN << " characters.\n";
            else cout << "  ! Message must be 1-" << MAX_PAYLOAD_LEN << " characters.\n";
    }
}

void actionTransmitNext(PriorityPacketList& q) {
    Packet p;
    if (!q.removeFront(p)) { cout << "  ! Nothing to transmit: the queue is empty.\n"; return; }
    transmitPacket(p);
}

void actionTransmitAll(PriorityPacketList& q) {
    if (q.isEmpty()) { cout << "  ! Nothing to transmit: the queue is empty.\n"; return; }
    Packet p;
    while (q.removeFront(p)) transmitPacket(p);
}

void actionPeek(const PriorityPacketList& q) {
    Packet p;
    if (!q.peek(p)) { cout << "  ! Queue is empty.\n"; return; }
    cout << "  Next to transmit: [ID " << p.id << ", priority " << p.priority << "] from "
         << p.sender << " : \"" << p.payload << "\"\n";
}

void actionCancel(PriorityPacketList& q) {
    int id;
    if (!parseInt(ask("  ID to cancel: "), id)) { cout << "  ! Invalid ID.\n"; return; }
    Packet p;
    if (q.removeById(id, p)) cout << "  - Packet " << id << " cancelled.\n";
    else cout << "  ! No waiting packet with ID " << id << ".\n";
}

void actionChangePriority(PriorityPacketList& q) {
    int id, pri;
    if (!parseInt(ask("  ID to re-prioritise: "), id)) { cout << "  ! Invalid ID.\n"; return; }
    if (!parseInt(ask("  New priority (1-10): "), pri)) { cout << "  ! Invalid priority.\n"; return; }
    if (!q.contains(id))                       { cout << "  ! No waiting packet with ID " << id << ".\n"; return; }
    if (q.changePriority(id, pri) == OK) cout << "  ~ Packet " << id << " moved to priority " << pri << ".\n";
    else cout << "  ! Priority must be between 1 and 10.\n";
}

void actionLoadSample(PriorityPacketList& q) {
    struct S { int pri; const char* who; const char* msg; };
    const S data[] = {
        {3, "Alice", "Weekly report attached"},
        {9, "Server-1", "ALERT: disk almost full"},
        {3, "Bob", "Lunch at 1 pm?"},
        {7, "Carol", "Meeting moved to 3 pm"},
        {9, "Server-2", "ALERT: login failures"},
        {1, "Newsletter", "Monthly digest"},
        {5, "Dave", "Please review my code"},
        {7, "Erin", "Invoice #4471 overdue"}
    };
    int added = 0;
    for (const S& s : data) {
        while (q.contains(g_autoId)) g_autoId++;
        if (q.add(g_autoId, s.pri, s.who, s.msg) == OK) { g_autoId++; added++; }
        else break;
    }
    cout << "  Loaded " << added << " sample packets (arrival order differs from transmit order).\n";
}

// ----------------------------------------------------------------------------
//  Automated tests: input / expected / actual / PASS-FAIL table
// ----------------------------------------------------------------------------
int g_pass = 0, g_total = 0;

void report(const string& name, const string& input, const string& expected, const string& actual) {
    bool ok = (expected == actual);
    g_total++; if (ok) g_pass++;
    cout << "TC" << setw(2) << setfill('0') << g_total << setfill(' ') << " " << name << "\n"
         << "     Input    : " << input    << "\n"
         << "     Expected : " << expected << "\n"
         << "     Actual   : " << actual   << "\n"
         << "     Result   : " << (ok ? "PASS" : "FAIL") << "\n\n";
}

string drainIds(PriorityPacketList& q) {
    string out; Packet p;
    while (q.removeFront(p)) { if (!out.empty()) out += " "; out += to_string(p.id); }
    return out.empty() ? "(none)" : out;
}

void runSelfTests() {
    g_pass = g_total = 0;
    cout << "==================== AUTOMATED TEST CASES ====================\n\n";

    { // TC01 normal
        PriorityPacketList q(10);
        q.add(1,3,"A","m"); q.add(2,5,"B","m"); q.add(3,3,"C","m"); q.add(4,1,"D","m");
        report("Normal: mixed priorities", "add (id,pri): (1,3) (2,5) (3,3) (4,1)",
               "2 1 3 4", drainIds(q));
    }
    { // TC02 FIFO ties
        PriorityPacketList q(10);
        for (int i = 1; i <= 5; i++) q.add(i,4,"S","m");
        report("Normal: FIFO among equal priorities", "five packets, all priority 4, ids 1..5",
               "1 2 3 4 5", drainIds(q));
    }
    { // TC03 empty transmit
        PriorityPacketList q(5); Packet p;
        bool r = q.removeFront(p);
        report("Boundary: transmit from EMPTY queue", "removeFront() on empty list",
               "false (no crash)", r ? "true" : "false (no crash)");
    }
    { // TC04 empty peek
        PriorityPacketList q(5); Packet p;
        report("Boundary: peek on EMPTY queue", "peek() on empty list",
               "false", q.peek(p) ? "true" : "false");
    }
    { // TC05 single
        PriorityPacketList q(5);
        q.add(7,6,"S","only");
        string r = drainIds(q);
        report("Boundary: single packet then empty", "add 1 packet, transmit all",
               "7, size 0, tail reset", r + ", size " + to_string(q.size()) + (q.first()==nullptr ? ", tail reset" : ", BROKEN"));
    }
    { // TC06 invalid priority
        PriorityPacketList q(5);
        string r = string(statusName(q.add(1,0,"S","m"))) + "/" + statusName(q.add(2,11,"S","m")) + "/" + statusName(q.add(3,-4,"S","m"));
        report("Invalid: priority out of range", "priorities 0, 11, -4",
               "INVALID_INPUT/INVALID_INPUT/INVALID_INPUT", r);
    }
    { // TC07 invalid text
        PriorityPacketList q(5);
        string r = string(statusName(q.add(1,5,"S",""))) + "/" + statusName(q.add(2,5,"","hello"));
        report("Invalid: empty message / empty sender", "payload \"\" ; sender \"\"",
               "INVALID_INPUT/INVALID_INPUT", r);
    }
    { // TC08 capacity
        PriorityPacketList q(3);
        q.add(1,5,"S","m"); q.add(2,5,"S","m"); q.add(3,5,"S","m");
        Status s4 = q.add(4,9,"S","m");
        report("Challenging: buffer capacity reached", "capacity 3, try to add a 4th (priority 9)",
               "BUFFER_FULL, size 3", string(statusName(s4)) + ", size " + to_string(q.size()));
    }
    { // TC09 duplicate id
        PriorityPacketList q(5);
        q.add(10,5,"S","m");
        Status s = q.add(10,8,"T","other");
        report("Challenging: duplicate packet ID", "add id 10 twice",
               "DUPLICATE_ID, size 1", string(statusName(s)) + ", size " + to_string(q.size()));
    }
    { // TC10 cancel
        PriorityPacketList q(10); Packet p;
        q.add(1,3,"S","m"); q.add(2,8,"S","m"); q.add(3,5,"S","m");
        bool a = q.removeById(3,p), b = q.removeById(99,p);
        string order = drainIds(q);
        report("Cancel: middle packet, then a missing ID", "queue 2,3,1 ; cancel 3 ; cancel 99",
               "true false ; remaining 2 1",
               string(a?"true":"false") + " " + (b?"true":"false") + " ; remaining " + order);
    }
    { // TC11 change priority
        PriorityPacketList q(10);
        q.add(1,2,"S","m"); q.add(2,2,"S","m"); q.add(3,2,"S","m");
        q.changePriority(3,9);
        report("Re-prioritise: promote last packet", "ids 1,2,3 all P2 ; set id 3 -> P9",
               "3 1 2", drainIds(q));
    }
    { // TC12 seq preserved
        PriorityPacketList q(10);
        q.add(1,2,"S","m"); q.add(2,2,"S","m"); q.add(3,2,"S","m");
        q.changePriority(1,5); q.changePriority(1,2);
        report("Challenging: promote then demote keeps FIFO place", "ids 1,2,3 P2 ; id1 -> P5 -> P2",
               "1 2 3", drainIds(q));
    }
    { // TC13 interleave
        PriorityPacketList q(10); Packet p;
        q.add(1,2,"S","m"); q.add(2,2,"S","m");
        q.removeFront(p);                       // transmits 1
        q.add(3,9,"S","m"); q.add(4,2,"S","m");
        report("Interleaved add / transmit", "add 1,2 (P2) ; send ; add 3 (P9), 4 (P2)",
               "3 2 4", drainIds(q));
    }
    { // TC14 parser
        int v = 0;
        string r;
        const char* bad[] = {"", "abc", "5x", "99999999999", "  "};
        for (const char* b : bad) r += parseInt(b, v) ? "T" : "F";
        report("Invalid: number parser", "\"\" \"abc\" \"5x\" \"99999999999\" \"  \"",
               "FFFFF", r);
    }
    { // TC15 stress vs oracle
        PriorityPacketList q(5000);
        vector<Packet> ref;
        mt19937 rng(2024);
        for (int i = 0; i < 1000; i++) {
            int pri = 1 + rng() % 10;
            q.add(i + 1, pri, "S", "m");
            Packet p; p.id = i + 1; p.priority = pri; p.seq = i; ref.push_back(p);
        }
        stable_sort(ref.begin(), ref.end(), [](const Packet& a, const Packet& b) { return a.priority > b.priority; });
        bool same = q.isCorrectlyOrdered();
        const Node* c = q.first();
        for (size_t i = 0; i < ref.size() && c; i++, c = c->next)
            if (c->data.id != ref[i].id) same = false;
        report("Stress: 1000 random packets vs std::stable_sort oracle", "1000 packets, priorities 1-10 (seed 2024)",
               "identical order, list invariant holds", same ? "identical order, list invariant holds" : "MISMATCH");
    }

    cout << "SUMMARY: " << g_pass << " / " << g_total << " test cases passed.\n";
}

// ----------------------------------------------------------------------------
//  Performance experiment (chrono). Only insertSorted() is inside the timer;
//  data generation, deletion of the list and all printing are outside it.
// ----------------------------------------------------------------------------
enum Scenario { BEST, AVERAGE, WORST };
const char* scenarioName(Scenario s) { return s == BEST ? "Best" : (s == AVERAGE ? "Average" : "Worst"); }

vector<Packet> makeData(int n, Scenario sc, unsigned seed) {
    vector<Packet> v(n);
    mt19937 rng(seed);
    for (int i = 0; i < n; i++) {
        v[i].id = i + 1; v[i].seq = i; v[i].sender = "S"; v[i].payload = "x";
        if (sc == BEST)         v[i].priority = MAX_PRIORITY - (int)((long)i * MAX_PRIORITY / n); // non-increasing -> always append
        else if (sc == AVERAGE) v[i].priority = 1 + (int)(rng() % MAX_PRIORITY);                   // uniform random
        else                    v[i].priority = (i == 0) ? 1 : 2;                                  // 1 then all 2s -> full walk each time
    }
    return v;
}

// One batch = reps x (build a list of n packets by insertSorted, then free it).
// Returns the elapsed microseconds for the whole batch and the comparisons of ONE build.
double timeBatch(const vector<Packet>& data, int reps, long& compsOneBuild, volatile int& sink) {
    int n = (int)data.size();
    auto t0 = chrono::steady_clock::now();
    for (int r = 0; r < reps; r++) {
        PriorityPacketList q(n + 1);
        long steps = 0;
        for (int i = 0; i < n; i++) steps += q.insertSorted(data[i]);
        compsOneBuild = steps;
        sink = sink + q.first()->data.id;
    }   // q is destroyed here (O(n), same for every case)
    auto t1 = chrono::steady_clock::now();
    return chrono::duration<double, micro>(t1 - t0).count();
}

void runBenchmark() {
    const int sizes[] = {100, 500, 1000, 2000, 5000};
    const int RUNS = 3;                 // repeat each measurement 3 times, report the mean
    const double MIN_BATCH_US = 50000;  // the system clock ticks every ~2 ms, so each run lasts >= 50 ms
    ofstream csv("benchmark_results.csv");
    csv << "scenario,n,run1_us,run2_us,run3_us,mean_us,comparisons,reps_per_run\n";

    cout << "==================== EXECUTION-TIME EXPERIMENT ====================\n";
    cout << "Operation timed: build a list of n packets with n x insertSorted() (then free it).\n";
    cout << "Each run repeats the build R times (R chosen so the run lasts >= 50 ms, because the\n";
    cout << "system clock is coarse) and reports microseconds PER build. Console I/O is excluded.\n";
    cout << "Mean of " << RUNS << " runs.\n\n";
    cout << left << setw(9) << "Case" << right << setw(7) << "n" << setw(10) << "R" << setw(11) << "run 1" << setw(11) << "run 2"
         << setw(11) << "run 3" << setw(12) << "mean (us)" << setw(14) << "comparisons" << "\n";
    cout << string(85, '-') << "\n";

    volatile int sink = 0;   // stops the optimiser from deleting the work
    for (int sc = BEST; sc <= WORST; sc++) {
        for (int n : sizes) {
            vector<Packet> data = makeData(n, (Scenario)sc, 1000);
            long comps = 0;
            int reps = 1;                                   // calibrate R
            while (timeBatch(data, reps, comps, sink) < MIN_BATCH_US) reps *= 2;
            double us[RUNS];
            for (int r = 0; r < RUNS; r++) {
                data = makeData(n, (Scenario)sc, 1000 + r); // fresh data per run (outside the timer)
                us[r] = timeBatch(data, reps, comps, sink) / reps;
            }
            double mean = (us[0] + us[1] + us[2]) / RUNS;
            cout << left << setw(9) << scenarioName((Scenario)sc) << right << setw(7) << n << setw(10) << reps << fixed << setprecision(2)
                 << setw(11) << us[0] << setw(11) << us[1] << setw(11) << us[2] << setw(12) << mean
                 << setw(14) << comps << "\n";
            csv << scenarioName((Scenario)sc) << "," << n << "," << us[0] << "," << us[1] << "," << us[2]
                << "," << mean << "," << comps << "," << reps << "\n";
        }
        cout << "\n";
    }
    cout.unsetf(ios::fixed);
    cout << "Results also saved to benchmark_results.csv\n";
}

// ----------------------------------------------------------------------------
//  Main menu
// ----------------------------------------------------------------------------
void printMenu() {
    cout << "\n=========== PRIORITY MESSAGE SCHEDULER (T3) ===========\n"
         << " 1. Add packet                 6. Cancel packet by ID\n"
         << " 2. Transmit next packet       7. Change packet priority\n"
         << " 3. Transmit ALL packets       8. Load sample packets\n"
         << " 4. Display queue              9. Run self-tests\n"
         << " 5. Peek next packet          10. Run timing experiment\n"
         << " 0. Exit\n"
         << "=======================================================\n";
}

int main(int argc, char** argv) {
    if (argc > 1) {
        string a = argv[1];
        if (a == "--selftest") { runSelfTests(); return 0; }
        if (a == "--bench")    { runBenchmark(); return 0; }
        cout << "Usage: scheduler [--selftest | --bench]\n";
        return 1;
    }

    PriorityPacketList queue(DEFAULT_CAPACITY);
    cout << "Priority-based message scheduler. Capacity: " << DEFAULT_CAPACITY
         << " packets. Priority 10 = most urgent; equal priorities go first-come-first-served.\n";

    while (!g_eof) {
        printMenu();
        int choice;
        string s = ask("Choose an option: ");
        if (g_eof) break;
        if (!parseInt(s, choice)) { cout << "  ! Please enter a number from the menu.\n"; continue; }
        switch (choice) {
            case 1:  actionAdd(queue);            break;
            case 2:  actionTransmitNext(queue);   break;
            case 3:  actionTransmitAll(queue);    break;
            case 4:  queue.display();             break;
            case 5:  actionPeek(queue);           break;
            case 6:  actionCancel(queue);         break;
            case 7:  actionChangePriority(queue); break;
            case 8:  actionLoadSample(queue);     break;
            case 9:  runSelfTests();              break;
            case 10: runBenchmark();              break;
            case 0:  cout << "Goodbye. " << g_transmitted << " packet(s) transmitted this session.\n"; return 0;
            default: cout << "  ! Unknown option.\n";
        }
    }
    return 0;
}
