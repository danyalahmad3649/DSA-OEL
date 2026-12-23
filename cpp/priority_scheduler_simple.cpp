// Priority Message Scheduler (DSA Lab 12, project T3)
// Packets wait in 10 linked lists, one per priority. Each list keeps a head and a
// tail pointer, so adding a packet never walks the list. The head of the highest
// non-empty list is sent next. A packet that keeps waiting moves up (aging).
// Everything is in this one file.
//
// Build and run:  g++ -std=c++17 -O2 -o scheduler priority_scheduler_simple.cpp
//                 scheduler
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <random>
#include <chrono>
using namespace std;

const int MAX_PACKETS = 20;
const int MAX_SENDER_LEN = 20;
const int MAX_MESSAGE_LEN = 60;
const int LEVELS = 10;       // priorities 1 to 10
const int AGE_AFTER = 3;     // a packet that waits for this many sends moves up one priority

// ---------------- The linked lists ----------------

struct Packet {
    int id;
    int priority;      // 1 to 10, higher number = more urgent. Aging can raise it.
    int original;      // the priority it was given
    int since;         // how many packets had been sent when it joined its list
    string sender;
    string message;
    Packet* next;      // the packet after this one (nullptr at the end)
};

struct Queues {
    Packet* head[LEVELS + 1] = {};   // front of each list (index = priority, 0 unused)
    Packet* tail[LEVELS + 1] = {};   // back of each list, so adding is O(1)
    int size[LEVELS + 1] = {};
    int count = 0;                   // how many packets are waiting in all lists
    int nextId = 1;                  // every new packet gets the next number as its ID
    int sends = 0;                   // how many packets have been sent, the clock for aging
};

Queues q;

bool validPriority(int p) { return p >= 1 && p <= LEVELS; }
bool isFull() { return q.count >= MAX_PACKETS; }

// Make a new packet. It is not in a list yet.
Packet* makePacket(int priority, string sender, string message) {
    return new Packet{q.nextId++, priority, priority, 0, sender, message, nullptr};
}

// Put the packet at the back of the list for its priority. No walking: O(1).
// Returns how many packets will be sent before it.
int insertPacket(Packet* p) {
    int level = p->priority;
    int ahead = 0;
    for (int i = level; i <= LEVELS; i++) ahead += q.size[i];
    p->since = q.sends;
    p->next = nullptr;
    if (q.tail[level] == nullptr) q.head[level] = p;          // the list was empty
    else q.tail[level]->next = p;                             // link it after the last one
    q.tail[level] = p;
    q.size[level]++;
    q.count++;
    return ahead;
}

// Remove and return the front packet of one list (the list must not be empty).
Packet* popFront(int level) {
    Packet* p = q.head[level];
    q.head[level] = p->next;
    if (q.head[level] == nullptr) q.tail[level] = nullptr;
    q.size[level]--;
    q.count--;
    p->next = nullptr;
    return p;
}

// The highest priority that has a packet waiting, or 0 if everything is empty.
int highestLevel() {
    for (int level = LEVELS; level >= 1; level--)
        if (q.head[level] != nullptr) return level;
    return 0;
}

// Take the packet with this ID out of its list. Returns it, or nullptr if not found.
Packet* takeOutPacket(int id) {
    for (int level = 1; level <= LEVELS; level++) {
        Packet* prev = nullptr;
        for (Packet* cur = q.head[level]; cur != nullptr; prev = cur, cur = cur->next) {
            if (cur->id != id) continue;
            if (prev == nullptr) return popFront(level);      // it was the first packet
            prev->next = cur->next;
            if (q.tail[level] == cur) q.tail[level] = prev;   // it was the last packet
            q.size[level]--;
            q.count--;
            cur->next = nullptr;
            return cur;
        }
    }
    return nullptr;
}

// Aging: a packet that has waited for AGE_AFTER sends moves up one priority.
// Each list is in joining order, so only the front packets need checking.
void agePackets(ostream& out) {
    for (int level = LEVELS - 1; level >= 1; level--) {
        while (q.head[level] != nullptr && q.sends - q.head[level]->since >= AGE_AFTER) {
            Packet* p = popFront(level);
            p->priority++;
            insertPacket(p);
            out << "  Aging: packet " << p->id << " waited " << AGE_AFTER << " sends, priority "
                << level << " -> " << p->priority << "\n";
        }
    }
}

// Delete every packet.
void freeAll() {
    for (int level = 1; level <= LEVELS; level++)
        while (q.head[level] != nullptr) delete popFront(level);
}

// The IDs in sending order, e.g. "2 1 3". Used by the tests.
string idsInOrder() {
    string s;
    for (int level = LEVELS; level >= 1; level--) {
        for (Packet* p = q.head[level]; p != nullptr; p = p->next) {
            if (!s.empty()) s += " ";
            s += to_string(p->id);
        }
    }
    return s.empty() ? "(none)" : s;
}
// ---------------- The actions ----------------
// Each action writes what the user should see to `out`.
// The menu passes cout. The web mode passes a text buffer.

// Returns how many packets are ahead of the new one, or -1 if nothing was added.
int addPacket(ostream& out, int priority, const string& sender, const string& message) {
    if (isFull()) {
        out << "Queue is full. Send a packet first.\n";
        return -1;
    }
    if (!validPriority(priority)) {
        out << "Priority must be between 1 and 10.\n";
        return -1;
    }
    if (sender.empty() || (int)sender.size() > MAX_SENDER_LEN) {
        out << "Sender must be 1-" << MAX_SENDER_LEN << " characters.\n";
        return -1;
    }
    if (message.empty() || (int)message.size() > MAX_MESSAGE_LEN) {
        out << "Message must be 1-" << MAX_MESSAGE_LEN << " characters.\n";
        return -1;
    }
    Packet* p = makePacket(priority, sender, message);
    int ahead = insertPacket(p);
    out << "Packet " << p->id << " added.\n";
    return ahead;
}

// Send the front packet of the highest list. Returns false if the queue is empty.
bool sendNextPacket(ostream& out) {
    int level = highestLevel();
    if (level == 0) {
        out << "Nothing to send. The queue is empty.\n";
        return false;
    }
    Packet* p = popFront(level);
    q.sends++;
    out << "SENT packet " << p->id << " (priority " << p->priority << ") from "
        << p->sender << ": " << p->message << "\n";
    delete p;
    agePackets(out);
    return true;
}
// Send every packet. Returns how many were sent.
int sendAllPackets(ostream& out) {
    if (q.count == 0) {
        out << "Nothing to send. The queue is empty.\n";
        return 0;
    }
    int sent = 0;
    while (q.count > 0) {
        sendNextPacket(out);
        sent++;
    }
    return sent;
}

// Print the whole queue as a table, in sending order.
void showQueue(ostream& out) {
    if (q.count == 0) {
        out << "The queue is empty.\n";
        return;
    }
    out << "Pos   ID    Priority    Sender      Message\n";
    int pos = 1;
    for (int level = LEVELS; level >= 1; level--) {
        for (Packet* p = q.head[level]; p != nullptr; p = p->next, pos++) {
            out << setw(3) << pos << "   " << setw(4) << p->id << "    " << setw(3) << p->priority
                << "         " << p->sender << "    " << p->message;
            if (p->original != p->priority) out << "   (aged from " << p->original << ")";
            out << "\n";
        }
    }
    out << "[" << q.count << "/" << MAX_PACKETS << " slots used]\n";
}
// Cancel a waiting packet. Returns false if there is no packet with this ID.
bool cancelPacket(ostream& out, int id) {
    Packet* p = takeOutPacket(id);
    if (p == nullptr) {
        out << "No packet with ID " << id << " is waiting.\n";
        return false;
    }
    delete p;
    out << "Packet " << id << " cancelled.\n";
    return true;
}

// Change a priority: take the packet out, change it, and put it back in its new place.
// Returns how many are ahead of it, or -1 on failure.
int changePriority(ostream& out, int id, int newPriority) {
    if (!validPriority(newPriority)) {
        out << "Priority must be between 1 and 10.\n";
        return -1;
    }
    Packet* p = takeOutPacket(id);
    if (p == nullptr) {
        out << "No packet with ID " << id << " is waiting.\n";
        return -1;
    }
    p->priority = newPriority;
    p->original = newPriority;
    int ahead = insertPacket(p);
    out << "Packet " << id << " now has priority " << newPriority << ".\n";
    return ahead;
}
// Add ready-made packets. Stops early if the queue fills up.
int loadSamples(ostream& out) {
    struct Sample { int priority; string sender; string message; };
    vector<Sample> samples = {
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
    for (const Sample& s : samples) {
        if (isFull()) break;
        insertPacket(makePacket(s.priority, s.sender, s.message));
        added++;
    }
    out << "Loaded " << added << " sample packets (arrival order differs from transmit order).\n";
    return added;
}

// ---------------- Test cases ----------------
// Each test works on an empty queue. The real queue is put back afterwards.

struct TestResult {
    int no;
    string name, input, expected, actual;
    bool pass;
};

vector<TestResult> runTests() {
    Queues saved = q;
    q = Queues();

    vector<TestResult> results;
    // Records one test. It passes when the expected and actual text match.
    auto check = [&](string name, string input, string expected, string actual) {
        results.push_back({(int)results.size() + 1, name, input, expected, actual, expected == actual});
    };
    // Empties the queue between tests. IDs start again at 1.
    auto reset = [&] { freeAll(); q = Queues(); };
    auto add = [&](int priority) { insertPacket(makePacket(priority, "S", "m")); };
    ostringstream quiet;                     // swallows what sending would print

    // TC1: higher priority goes first, equal priorities keep their arrival order
    add(3); add(9); add(3);
    check("Normal: mixed priorities", "priorities 3, 9, 3 (IDs 1, 2, 3)", "2 1 3", idsInOrder());
    reset();

    // TC2: take a packet out of an empty queue
    check("Boundary: remove from empty queue", "empty queue, cancel ID 1", "nothing removed",
          takeOutPacket(1) == nullptr ? "nothing removed" : "packet removed");

    // TC3: priorities outside 1 to 10 are refused
    check("Invalid: priority out of range", "priorities 11 and 0", "false false",
          string(validPriority(11) ? "true" : "false") + " " + (validPriority(0) ? "true" : "false"));

    // TC4: fill the queue, then check that it reports full
    for (int i = 0; i < MAX_PACKETS; i++) add(5);
    check("Challenging: queue capacity", "add 20 packets, then check if the queue is full",
          "true, 20 waiting", string(isFull() ? "true" : "false") + ", " + to_string(q.count) + " waiting");
    reset();

    // TC5: the tail pointer must move back when the last packet is cancelled
    add(4); add(4);
    delete takeOutPacket(2);
    add(4);
    check("Tail pointer: cancel the last packet", "add 4, 4, cancel ID 2, add 4", "1 3", idsInOrder());
    reset();

    // TC6: waiting raises the priority
    add(2); add(9); add(9); add(9);
    for (int i = 0; i < AGE_AFTER; i++) sendNextPacket(quiet);
    check("Aging: waiting raises priority", "one priority 2, three priority 9, send 3",
          "priority 3", "priority " + to_string(highestLevel()));
    reset();

    // TC7: a low priority packet is sent even while urgent packets keep arriving
    add(1);
    int sendsNeeded = 0;
    bool sent = false;
    while (!sent && sendsNeeded < 100) {
        add(10);
        ostringstream one;
        sendNextPacket(one);
        sendsNeeded++;
        sent = one.str().find("SENT packet 1 (") != string::npos;
    }
    check("Challenging: no starvation", "priority 1, then a priority 10 before every send",
          "sent", sent ? "sent" : "still waiting");
    reset();
    q = saved;
    return results;
}
void printTests(ostream& out, const vector<TestResult>& results) {
    out << "===================== TEST CASES =====================\n\n";
    int passed = 0;
    for (const TestResult& t : results) {
        out << "TC" << t.no << " " << t.name << "\n"
            << "    Input:    " << t.input << "\n"
            << "    Expected: " << t.expected << "\n"
            << "    Actual:   " << t.actual << "\n"
            << "    Result:   " << (t.pass ? "PASS" : "FAIL") << "\n\n";
        if (t.pass) passed++;
    }
    out << "Tests finished: " << passed << " of " << results.size() << " passed.\n\n";
}

// ---------------- Timing experiment ----------------
// Compares the 10 queues with the earlier design, one sorted list built by insertion
// sort. Only the inserting is timed. Making the random numbers is not.

// Earlier design: walk the sorted list and link the packet after all equal or higher ones.
void sortedInsert(Packet*& head, Packet* p) {
    if (head == nullptr || p->priority > head->priority) {
        p->next = head;
        head = p;
        return;
    }
    Packet* cur = head;
    while (cur->next != nullptr && cur->next->priority >= p->priority) cur = cur->next;
    p->next = cur->next;
    cur->next = p;
}

struct TimingRow {
    int n;
    double runs[3];     // 10 queues: microseconds to build the queue, three runs
    double mean;
    double sorted;      // one sorted list: mean of the same three runs
};

vector<TimingRow> runTiming() {
    Queues saved = q;
    q = Queues();

    vector<TimingRow> rows;
    for (int n : {100, 500, 1000}) {
        const int REPS = 1000000 / n;     // repeat so that a run lasts long enough to measure
        TimingRow row;
        row.n = n;
        row.sorted = 0;
        for (int r = 0; r < 3; r++) {
            mt19937 rng(r + 1);
            vector<int> priorities(n);
            for (int& x : priorities) x = 1 + rng() % 10;

            auto start = chrono::steady_clock::now();
            for (int rep = 0; rep < REPS; rep++) {
                for (int x : priorities) insertPacket(makePacket(x, "S", "m"));
                freeAll();
            }
            auto middle = chrono::steady_clock::now();
            for (int rep = 0; rep < REPS; rep++) {
                Packet* head = nullptr;
                for (int x : priorities) sortedInsert(head, makePacket(x, "S", "m"));
                while (head != nullptr) {
                    Packet* p = head;
                    head = head->next;
                    delete p;
                }
            }
            auto end = chrono::steady_clock::now();
            row.runs[r] = chrono::duration<double, micro>(middle - start).count() / REPS;
            row.sorted += chrono::duration<double, micro>(end - middle).count() / REPS / 3;
        }
        row.mean = (row.runs[0] + row.runs[1] + row.runs[2]) / 3;
        rows.push_back(row);
    }

    q = saved;
    return rows;
}

void printTiming(ostream& out, const vector<TimingRow>& rows) {
    out << "=============== TIMING EXPERIMENT ===============\n";
    out << "Time to build a queue of n packets (microseconds, mean of 3 runs)\n\n";
    out << "           ------------- 10 queues -------------   sorted list\n";
    out << "     n     run 1     run 2     run 3      mean          mean\n";
    out << fixed << setprecision(1);
    for (const TimingRow& r : rows) {
        out << setw(6) << r.n << setw(10) << r.runs[0] << setw(10) << r.runs[1]
            << setw(10) << r.runs[2] << setw(10) << r.mean << setw(14) << r.sorted << "\n";
    }
    out.unsetf(ios::fixed);
    out << "\n";
}
// ---------------- The menu ----------------

void runMenu() {
    int choice = 0;
    while (true) {
        cout << "\n1. Add packet          5. Cancel packet\n"
             << "2. Send next           6. Change priority\n"
             << "3. Send all            7. Run test cases\n"
             << "4. Show queue          8. Timing experiment\n"
             << "9. Load sample packets 0. Exit\n"
             << "Choose: ";
        if (!(cin >> choice)) break;       // stop if the input is not a number

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            int priority;
            string sender, message;
            cout << "Priority (1-10): ";
            cin >> priority;
            cin.ignore();                  // skip the end of the line
            cout << "Sender name: ";
            getline(cin, sender);
            cout << "Message: ";
            getline(cin, message);
            addPacket(cout, priority, sender, message);
        } else if (choice == 2) {
            sendNextPacket(cout);
        } else if (choice == 3) {
            sendAllPackets(cout);
        } else if (choice == 4) {
            showQueue(cout);
        } else if (choice == 5) {
            int id;
            cout << "ID to cancel: ";
            cin >> id;
            cancelPacket(cout, id);
        } else if (choice == 6) {
            int id, priority;
            cout << "ID to change: ";
            cin >> id;
            cout << "New priority (1-10): ";
            cin >> priority;
            changePriority(cout, id, priority);
        } else if (choice == 7) {
            printTests(cout, runTests());
        } else if (choice == 8) {
            printTiming(cout, runTiming());
        } else if (choice == 9) {
            loadSamples(cout);
        } else {
            cout << "Unknown option.\n";
        }
    }
    cout << "Goodbye.\n";
}

// =====================================================================
//  WEB MODE (only built with -DWEB_API, used by the browser page).
//  It reads one command per line and prints one JSON line per command.
//  You can skip this part when reading the program.
// =====================================================================
#ifdef WEB_API

string jsonText(const string& s) {
    string out = "\"";
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out + "\"";
}

string packetsJson() {
    string s = "[";
    for (int level = LEVELS; level >= 1; level--) {          // sending order
        for (Packet* p = q.head[level]; p != nullptr; p = p->next) {
            if (s.size() > 1) s += ",";
            s += "{\"id\":" + to_string(p->id) + ",\"priority\":" + to_string(p->priority) +
                 ",\"original\":" + to_string(p->original) +
                 ",\"sender\":" + jsonText(p->sender) + ",\"message\":" + jsonText(p->message) + "}";
        }
    }
    return s + "]";
}

// Every reply has ok, the console text and the whole queue. `extra` adds more fields.
string reply(bool ok, const string& console, const string& extra = "") {
    return string("{\"ok\":") + (ok ? "true" : "false") + ",\"console\":" + jsonText(console) +
           ",\"queue\":{\"count\":" + to_string(q.count) + ",\"capacity\":" + to_string(MAX_PACKETS) +
           ",\"packets\":" + packetsJson() + "}" + extra + "}";
}
bool toInt(const string& s, int& value) {
    try {
        size_t used = 0;
        value = stoi(s, &used);
        return used == s.size();
    } catch (...) {
        return false;
    }
}

vector<string> splitTabs(const string& line) {
    vector<string> parts;
    string current;
    for (char c : line) {
        if (c == '\t') { parts.push_back(current); current.clear(); }
        else current += c;
    }
    parts.push_back(current);
    return parts;
}

int main() {
    string line;
    while (getline(cin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        vector<string> f = splitTabs(line);
        string cmd = f[0];
        ostringstream buf;             // collects the text the action prints
        string out;

        if (cmd == "QUIT") {
            break;
        } else if (cmd == "STATE" || cmd == "SHOW") {
            if (cmd == "SHOW") showQueue(buf);
            out = reply(true, buf.str());
        } else if (cmd == "ADD") {                          // ADD, priority, sender, message
            int priority = 0;
            if (f.size() < 4 || !toInt(f[1], priority)) {
                out = reply(false, "Priority must be a whole number from 1 to 10.\n");
            } else {
                int ahead = addPacket(buf, priority, f[2], f[3]);
                out = reply(ahead >= 0, buf.str(),
                            ",\"id\":" + to_string(q.nextId - 1) + ",\"ahead\":" + to_string(ahead));
            }
        } else if (cmd == "SEND") {
            bool ok = sendNextPacket(buf);
            out = reply(ok, buf.str());
        } else if (cmd == "SENDALL") {
            int sent = sendAllPackets(buf);
            out = reply(sent > 0, buf.str());
        } else if (cmd == "SAMPLE") {
            loadSamples(buf);
            out = reply(true, buf.str());
        } else if (cmd == "CANCEL") {                       // CANCEL, id
            int id = 0;
            if (f.size() < 2 || !toInt(f[1], id)) {
                out = reply(false, "Enter a valid packet ID.\n");
            } else {
                bool ok = cancelPacket(buf, id);
                out = reply(ok, buf.str());
            }
        } else if (cmd == "PRIO") {                         // PRIO, id, new priority
            int id = 0, priority = 0;
            if (f.size() < 3 || !toInt(f[1], id) || !toInt(f[2], priority)) {
                out = reply(false, "Enter a valid packet ID and priority.\n");
            } else {
                int ahead = changePriority(buf, id, priority);
                out = reply(ahead >= 0, buf.str());
            }
        } else if (cmd == "TESTS") {
            vector<TestResult> results = runTests();
            printTests(buf, results);
            string list = "[";
            for (const TestResult& t : results) {
                if (list.size() > 1) list += ",";
                list += "{\"no\":" + to_string(t.no) + ",\"name\":" + jsonText(t.name) +
                        ",\"expected\":" + jsonText(t.expected) + ",\"actual\":" + jsonText(t.actual) +
                        ",\"pass\":" + (t.pass ? "true" : "false") + "}";
            }
            out = reply(true, buf.str(), ",\"tests\":" + list + "]");
        } else if (cmd == "TIMING") {
            vector<TimingRow> rows = runTiming();
            printTiming(buf, rows);
            string list = "[";
            for (const TimingRow& r : rows) {
                ostringstream t;
                t << fixed << setprecision(1)
                  << "{\"n\":" << r.n << ",\"runs\":[" << r.runs[0] << "," << r.runs[1] << ","
                  << r.runs[2] << "],\"mean\":" << r.mean << ",\"sorted\":" << r.sorted << "}";
                if (list.size() > 1) list += ",";
                list += t.str();
            }
            out = reply(true, buf.str(), ",\"timing\":" + list + "]");
        } else {
            out = reply(false, "Unknown command.\n");
        }
        cout << out << "\n" << flush;
    }
    return 0;
}

#else

int main() {
    runMenu();
    return 0;
}

#endif
