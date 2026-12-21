// packet_queue.h
// The core of the scheduler: a singly linked list kept sorted by priority
// (insertion sort). Shared by the console menu and by the web bridge.

#ifndef PACKET_QUEUE_H
#define PACKET_QUEUE_H

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <random>
#include <chrono>
using namespace std;

struct Packet {
    int id;
    int priority;      // 1 to 10, higher number = more urgent
    string sender;
    string message;
    Packet* next;
};

const int MAX_PACKETS = 20;
const int MAX_SENDER_LEN = 20;
const int MAX_MESSAGE_LEN = 60;

Packet* head = nullptr;   // front of the list = next packet to send
int count = 0;            // how many packets are waiting
int nextId = 1;           // every new packet gets the next number as its ID

bool validPriority(int p) { return p >= 1 && p <= 10; }
bool isFull() { return count >= MAX_PACKETS; }

// Create a new packet (not yet in the list).
Packet* makePacket(int priority, string sender, string message) {
    Packet* p = new Packet;
    p->id = nextId++;
    p->priority = priority;
    p->sender = sender;
    p->message = message;
    p->next = nullptr;
    return p;
}

// Put a packet into the list, keeping the list sorted by priority.
// Packets with the same priority stay in arrival order.
// Returns how many packets are in front of the new one.
int insertPacket(Packet* p) {
    count++;
    // Empty list, or this packet is more urgent than the first one
    if (head == nullptr || p->priority > head->priority) {
        p->next = head;
        head = p;
        return 0;
    }
    // Walk along until the next packet is less urgent than this one
    Packet* cur = head;
    int inFront = 1;                       // the head is in front of it
    while (cur->next != nullptr && cur->next->priority >= p->priority) {
        cur = cur->next;
        inFront++;
    }
    p->next = cur->next;
    cur->next = p;
    return inFront;
}

// Remove the packet with this ID from the list and return it (or nullptr).
Packet* takeOutPacket(int id) {
    Packet* prev = nullptr;
    Packet* cur = head;
    while (cur != nullptr && cur->id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) return nullptr;

    if (prev == nullptr) head = cur->next;   // it was the first packet
    else prev->next = cur->next;
    count--;
    cur->next = nullptr;
    return cur;
}

// Delete every packet in the list.
void freeAll() {
    while (head != nullptr) {
        Packet* p = head;
        head = head->next;
        delete p;
    }
    count = 0;
}

// The IDs in the order they will be sent, e.g. "2 1 3" (or "(none)").
string idsInOrder() {
    if (head == nullptr) return "(none)";
    string s;
    for (Packet* p = head; p != nullptr; p = p->next) {
        if (!s.empty()) s += " ";
        s += to_string(p->id);
    }
    return s;
}

// Add the built-in sample packets (stops early if the queue fills up).
// Returns how many were added.
int loadSamplePackets() {
    struct Sample { int priority; const char* sender; const char* message; };
    const Sample data[] = {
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
    for (const Sample& s : data) {
        if (isFull()) break;
        insertPacket(makePacket(s.priority, s.sender, s.message));
        added++;
    }
    return added;
}

// ----------------------------------------------------------------------------
//  JSON helpers (used by the web bridge)
// ----------------------------------------------------------------------------
string jsonEscape(const string& s) {
    string out;
    for (char c : s) {
        if (c == '"') out += "\\\"";
        else if (c == '\\') out += "\\\\";
        else if (c == '\n') out += "\\n";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}

string quoted(const string& s) { return "\"" + jsonEscape(s) + "\""; }

string packetJson(const Packet* p) {
    return "{\"id\":" + to_string(p->id) + ",\"priority\":" + to_string(p->priority) +
           ",\"sender\":" + quoted(p->sender) + ",\"message\":" + quoted(p->message) + "}";
}

string queueJson() {
    string s = "{\"count\":" + to_string(count) + ",\"capacity\":" + to_string(MAX_PACKETS) + ",\"packets\":[";
    bool first = true;
    for (Packet* p = head; p != nullptr; p = p->next) {
        if (!first) s += ",";
        first = false;
        s += packetJson(p);
    }
    return s + "]}";
}

// ----------------------------------------------------------------------------
//  Test cases. They use a queue of their own; the real queue is restored after.
// ----------------------------------------------------------------------------
struct TestResult {
    int no;
    string name, input, expected, actual;
    bool pass;
};

vector<TestResult> runTests() {
    Packet* savedHead = head;
    int savedCount = count, savedNextId = nextId;
    head = nullptr; count = 0; nextId = 1;

    vector<TestResult> results;
    auto check = [&](string name, string input, string expected, string actual) {
        results.push_back({(int)results.size() + 1, name, input, expected, actual, expected == actual});
    };

    // TC1 normal: higher priority first, equal priorities in arrival order
    insertPacket(makePacket(3, "A", "m"));   // ID 1
    insertPacket(makePacket(9, "B", "m"));   // ID 2
    insertPacket(makePacket(3, "C", "m"));   // ID 3
    check("Normal: mixed priorities", "priorities 3, 9, 3 (IDs 1, 2, 3)", "2 1 3", idsInOrder());
    freeAll();

    // TC2 boundary: take a packet out of an empty queue
    check("Boundary: remove from empty queue", "empty queue, cancel ID 1", "nothing removed",
          takeOutPacket(1) == nullptr ? "nothing removed" : "packet removed");

    // TC3 invalid: priorities outside 1 to 10
    check("Invalid: priority out of range", "priorities 11 and 0", "false false",
          string(validPriority(11) ? "true" : "false") + " " + (validPriority(0) ? "true" : "false"));

    // TC4 challenging: fill the queue, then check it is full
    for (int i = 0; i < MAX_PACKETS; i++) insertPacket(makePacket(5, "S", "m"));
    check("Challenging: queue capacity", "add 20 packets, then check if the queue is full",
          "true, 20 waiting", string(isFull() ? "true" : "false") + ", " + to_string(count) + " waiting");
    freeAll();

    head = savedHead; count = savedCount; nextId = savedNextId;
    return results;
}

// ----------------------------------------------------------------------------
//  Timing experiment: how long does it take to build a queue of n packets?
//  Only the inserting is timed. Creating the random numbers is not.
// ----------------------------------------------------------------------------
struct TimingRow {
    int n;
    double runs[3];   // microseconds per build
    double mean;
};

vector<TimingRow> runTiming() {
    const int sizes[] = {100, 500, 1000};

    Packet* savedHead = head;
    int savedCount = count, savedNextId = nextId;
    head = nullptr; count = 0;

    vector<TimingRow> rows;
    for (int n : sizes) {
        // One build is very fast, so repeat it. Fewer repeats for bigger n keeps each run
        // long enough for the clock to measure (a run should take a few milliseconds or more).
        const int REPS = 100000 / n;
        TimingRow row;
        row.n = n;
        for (int r = 0; r < 3; r++) {
            mt19937 rng(r + 1);
            vector<int> priorities(n);
            for (int& x : priorities) x = 1 + rng() % 10;

            auto start = chrono::steady_clock::now();
            for (int rep = 0; rep < REPS; rep++) {
                for (int x : priorities) insertPacket(makePacket(x, "S", "m"));
                freeAll();
            }
            auto end = chrono::steady_clock::now();
            row.runs[r] = chrono::duration<double, micro>(end - start).count() / REPS;
        }
        row.mean = (row.runs[0] + row.runs[1] + row.runs[2]) / 3;
        rows.push_back(row);
    }

    head = savedHead; count = savedCount; nextId = savedNextId;
    return rows;
}

#endif
