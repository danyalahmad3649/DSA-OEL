// Priority Message Scheduler (simple version)
// The packets are stored in a linked list that is always sorted by priority.
// The packet at the front of the list is the next one to send.

#include <iostream>
#include <iomanip>
#include <string>
#include <random>
#include <vector>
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
Packet* head = nullptr;   // front of the list = next packet to send
int count = 0;            // how many packets are waiting
int nextId = 1;           // every new packet gets the next number as its ID

bool validPriority(int p) { return p >= 1 && p <= 10; }
bool isFull() { return count >= MAX_PACKETS; }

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
// Packets with the same priority stay in the order they arrived.
void insertPacket(Packet* p) {
    count++;
    // Empty list, or this packet is more urgent than the first one
    if (head == nullptr || p->priority > head->priority) {
        p->next = head;
        head = p;
        return;
    }
    // Walk along until the next packet is less urgent than this one
    Packet* cur = head;
    while (cur->next != nullptr && cur->next->priority >= p->priority) {
        cur = cur->next;
    }
    p->next = cur->next;
    cur->next = p;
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

void addPacket(int priority, string sender, string message) {
    if (isFull()) {
        cout << "Queue is full. Send a packet first.\n";
        return;
    }
    Packet* p = makePacket(priority, sender, message);
    insertPacket(p);
    cout << "Packet " << p->id << " added.\n";
}

void sendNextPacket() {
    if (head == nullptr) {
        cout << "Nothing to send. The queue is empty.\n";
        return;
    }
    Packet* p = takeOutPacket(head->id);
    cout << "SENT packet " << p->id << " (priority " << p->priority << ") from "
         << p->sender << ": " << p->message << "\n";
    delete p;
}

void showQueue() {
    if (head == nullptr) {
        cout << "The queue is empty.\n";
        return;
    }
    cout << "ID    Priority    Sender      Message\n";
    for (Packet* p = head; p != nullptr; p = p->next) {
        cout << p->id << "     " << p->priority << "           "
             << p->sender << "    " << p->message << "\n";
    }
}

void cancelPacket(int id) {
    Packet* p = takeOutPacket(id);
    if (p == nullptr) {
        cout << "No packet with ID " << id << " is waiting.\n";
        return;
    }
    delete p;
    cout << "Packet " << id << " cancelled.\n";
}

void changePriority(int id, int newPriority) {
    Packet* p = takeOutPacket(id);
    if (p == nullptr) {
        cout << "No packet with ID " << id << " is waiting.\n";
        return;
    }
    p->priority = newPriority;
    insertPacket(p);   // put it back in the right place
    cout << "Packet " << id << " now has priority " << newPriority << ".\n";
}

// ----------------------------------------------------------------------------
//  Test cases: input / expected / actual / PASS or FAIL
//  The tests use an empty queue of their own, and the real queue is restored afterwards.
// ----------------------------------------------------------------------------
string yesNo(bool b) { return b ? "true" : "false"; }

void printTest(int no, string name, string input, string expected, string actual) {
    cout << "TC" << no << " " << name << "\n"
         << "    Input:    " << input << "\n"
         << "    Expected: " << expected << "\n"
         << "    Actual:   " << actual << "\n"
         << "    Result:   " << (expected == actual ? "PASS" : "FAIL") << "\n\n";
}

void runTests() {
    Packet* savedHead = head;
    int savedCount = count, savedNextId = nextId;
    head = nullptr; count = 0; nextId = 1;

    cout << "===================== TEST CASES =====================\n\n";

    // TC1 normal: higher priority first, equal priorities in arrival order
    insertPacket(makePacket(3, "A", "m"));   // ID 1
    insertPacket(makePacket(9, "B", "m"));   // ID 2
    insertPacket(makePacket(3, "C", "m"));   // ID 3
    printTest(1, "Normal: mixed priorities",
              "priorities 3, 9, 3 (IDs 1, 2, 3)", "2 1 3", idsInOrder());
    freeAll();

    // TC2 boundary: take a packet out of an empty queue
    printTest(2, "Boundary: remove from empty queue",
              "empty queue, cancel ID 1", "nothing removed",
              takeOutPacket(1) == nullptr ? "nothing removed" : "packet removed");

    // TC3 invalid: priorities outside 1 to 10
    printTest(3, "Invalid: priority out of range",
              "priorities 11 and 0", "false false",
              yesNo(validPriority(11)) + " " + yesNo(validPriority(0)));

    // TC4 challenging: fill the queue, then try one more
    for (int i = 0; i < MAX_PACKETS; i++) insertPacket(makePacket(5, "S", "m"));
    printTest(4, "Challenging: queue capacity",
              "add 20 packets, then check if the queue is full", "true, 20 waiting",
              yesNo(isFull()) + ", " + to_string(count) + " waiting");
    freeAll();

    cout << "Tests finished.\n\n";
    head = savedHead; count = savedCount; nextId = savedNextId;
}

// ----------------------------------------------------------------------------
//  Timing experiment: time how long it takes to build a queue of n packets.
//  Only the inserting is timed. Creating the random numbers and printing are not.
// ----------------------------------------------------------------------------
void runTiming() {
    const int REPS = 100;      // one build is very fast, so repeat it to get a measurable time
    int sizes[] = {100, 500, 1000};

    cout << "=============== TIMING EXPERIMENT ===============\n";
    cout << "Time for one build of n packets (microseconds, mean of 3 runs)\n\n";
    cout << "     n     run 1     run 2     run 3      mean\n";

    Packet* savedHead = head;
    int savedCount = count;
    head = nullptr; count = 0;

    for (int n : sizes) {
        double runs[3];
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
            runs[r] = chrono::duration<double, micro>(end - start).count() / REPS;
        }
        double mean = (runs[0] + runs[1] + runs[2]) / 3;
        cout << setw(6) << n << fixed << setprecision(1)
             << setw(10) << runs[0] << setw(10) << runs[1] << setw(10) << runs[2]
             << setw(10) << mean << "\n";
    }
    cout.unsetf(ios::fixed);
    cout << "\n";

    head = savedHead; count = savedCount;
}

// ----------------------------------------------------------------------------
//  Main menu
// ----------------------------------------------------------------------------
int main() {
    int choice = 0;
    while (true) {
        cout << "\n1. Add packet      5. Cancel packet\n"
             << "2. Send next       6. Change priority\n"
             << "3. Send all        7. Run test cases\n"
             << "4. Show queue      8. Timing experiment\n"
             << "0. Exit\n"
             << "Choose: ";
        if (!(cin >> choice)) break;   // stop if the input is not a number

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            int priority;
            string sender, message;
            cout << "Priority (1-10): ";
            cin >> priority;
            cin.ignore();                 // skip the end of the line
            cout << "Sender name: ";
            getline(cin, sender);
            cout << "Message: ";
            getline(cin, message);
            if (!validPriority(priority)) cout << "Priority must be between 1 and 10.\n";
            else addPacket(priority, sender, message);
        } else if (choice == 2) {
            sendNextPacket();
        } else if (choice == 3) {
            while (head != nullptr) sendNextPacket();
        } else if (choice == 4) {
            showQueue();
        } else if (choice == 5) {
            int id;
            cout << "ID to cancel: ";
            cin >> id;
            cancelPacket(id);
        } else if (choice == 6) {
            int id, priority;
            cout << "ID to change: ";
            cin >> id;
            cout << "New priority (1-10): ";
            cin >> priority;
            if (!validPriority(priority)) cout << "Priority must be between 1 and 10.\n";
            else changePriority(id, priority);
        } else if (choice == 7) {
            runTests();
        } else if (choice == 8) {
            runTiming();
        } else {
            cout << "Unknown option.\n";
        }
    }
    cout << "Goodbye.\n";
    return 0;
}
