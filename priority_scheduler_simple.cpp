// Priority Message Scheduler (console menu)
// The data structure and the actions live in packet_queue.h.
// This file only reads what the user types and shows the results.

#include "packet_queue.h"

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
        } else {
            cout << "Unknown option.\n";
        }
    }
    cout << "Goodbye.\n";
    return 0;
}
