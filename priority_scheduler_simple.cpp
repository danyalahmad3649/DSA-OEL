// Priority Message Scheduler (console menu)
// The data structure lives in packet_queue.h. This file only handles the menu.

#include "packet_queue.h"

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

void printTests() {
    cout << "===================== TEST CASES =====================\n\n";
    for (const TestResult& t : runTests()) {
        cout << "TC" << t.no << " " << t.name << "\n"
             << "    Input:    " << t.input << "\n"
             << "    Expected: " << t.expected << "\n"
             << "    Actual:   " << t.actual << "\n"
             << "    Result:   " << (t.pass ? "PASS" : "FAIL") << "\n\n";
    }
    cout << "Tests finished.\n\n";
}

void printTiming() {
    cout << "=============== TIMING EXPERIMENT ===============\n";
    cout << "Time for one build of n packets (microseconds, mean of 3 runs)\n\n";
    cout << "     n     run 1     run 2     run 3      mean\n";
    cout << fixed << setprecision(1);
    for (const TimingRow& r : runTiming()) {
        cout << setw(6) << r.n << setw(10) << r.runs[0] << setw(10) << r.runs[1]
             << setw(10) << r.runs[2] << setw(10) << r.mean << "\n";
    }
    cout.unsetf(ios::fixed);
    cout << "\n";
}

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
            printTests();
        } else if (choice == 8) {
            printTiming();
        } else {
            cout << "Unknown option.\n";
        }
    }
    cout << "Goodbye.\n";
    return 0;
}
