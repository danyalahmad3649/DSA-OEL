// scheduler_api.cpp
// Lets the web page use the real C++ scheduler.
// It reads one command per line from stdin (fields separated by TAB)
// and writes one JSON line per command to stdout.
// The Python bridge (server.py) is the only thing that talks to it.

#include "packet_queue.h"

string reply(bool ok, const string& message, const string& extra = "") {
    return string("{\"ok\":") + (ok ? "true" : "false") +
           ",\"message\":" + quoted(message) +
           ",\"queue\":" + queueJson() + extra + "}";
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

string num(double x) {
    ostringstream out;
    out << fixed << setprecision(1) << x;
    return out.str();
}

int main() {
    string line;
    while (getline(cin, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        vector<string> f = splitTabs(line);
        string cmd = f[0];
        string out;

        if (cmd == "QUIT") {
            break;
        } else if (cmd == "STATE") {
            out = reply(true, "Queue loaded.");

        } else if (cmd == "ADD") {                       // ADD, priority, sender, message
            int priority;
            if (f.size() < 4 || !toInt(f[1], priority) || !validPriority(priority))
                out = reply(false, "Priority must be a whole number from 1 to 10.");
            else if (f[2].empty() || (int)f[2].size() > MAX_SENDER_LEN)
                out = reply(false, "Sender must be 1 to 20 characters.");
            else if (f[3].empty() || (int)f[3].size() > MAX_MESSAGE_LEN)
                out = reply(false, "Message must be 1 to 60 characters.");
            else if (isFull())
                out = reply(false, "Queue is full. Send a packet first.");
            else {
                Packet* p = makePacket(priority, f[2], f[3]);
                int walked = insertPacket(p);
                out = reply(true, "Packet " + to_string(p->id) + " added.",
                            ",\"id\":" + to_string(p->id) + ",\"walked\":" + to_string(walked));
            }

        } else if (cmd == "SEND") {
            if (head == nullptr) {
                out = reply(false, "Nothing to send. The queue is empty.");
            } else {
                Packet* p = takeOutPacket(head->id);
                string msg = "Sent packet " + to_string(p->id) + " (priority " + to_string(p->priority) +
                             ") from " + p->sender + ": " + p->message;
                out = reply(true, msg, ",\"packet\":" + packetJson(p));
                delete p;
            }

        } else if (cmd == "PEEK") {
            if (head == nullptr) {
                out = reply(false, "Queue is empty.");
            } else {
                string msg = "Next to send: packet " + to_string(head->id) + " (priority " +
                             to_string(head->priority) + ") from " + head->sender + ": " + head->message;
                out = reply(true, msg, ",\"packet\":" + packetJson(head));
            }

        } else if (cmd == "SAMPLE") {
            int added = loadSamplePackets();
            out = reply(true, "Loaded " + to_string(added) +
                        " sample packets (arrival order differs from transmit order).");

        } else if (cmd == "SENDALL") {
            if (head == nullptr) {
                out = reply(false, "Nothing to send. The queue is empty.");
            } else {
                int sent = 0;
                string list = "[";
                while (head != nullptr) {
                    Packet* p = takeOutPacket(head->id);
                    if (sent > 0) list += ",";
                    list += packetJson(p);
                    sent++;
                    delete p;
                }
                out = reply(true, to_string(sent) + " packets sent.", ",\"packets\":" + list + "]");
            }

        } else if (cmd == "CANCEL") {                    // CANCEL, id
            int id;
            if (f.size() < 2 || !toInt(f[1], id)) {
                out = reply(false, "Enter a valid packet ID.");
            } else {
                Packet* p = takeOutPacket(id);
                if (p == nullptr) out = reply(false, "No packet with ID " + to_string(id) + " is waiting.");
                else { delete p; out = reply(true, "Packet " + to_string(id) + " cancelled."); }
            }

        } else if (cmd == "PRIO") {                      // PRIO, id, new priority
            int id, priority;
            if (f.size() < 3 || !toInt(f[1], id) || !toInt(f[2], priority)) {
                out = reply(false, "Enter a valid packet ID and priority.");
            } else if (!validPriority(priority)) {
                out = reply(false, "Priority must be a whole number from 1 to 10.");
            } else {
                Packet* p = takeOutPacket(id);
                if (p == nullptr) {
                    out = reply(false, "No packet with ID " + to_string(id) + " is waiting.");
                } else {
                    p->priority = priority;
                    int walked = insertPacket(p);
                    out = reply(true, "Packet " + to_string(id) + " now has priority " + to_string(priority) + ".",
                                ",\"id\":" + to_string(id) + ",\"walked\":" + to_string(walked));
                }
            }

        } else if (cmd == "TESTS") {
            string list = "[";
            vector<TestResult> results = runTests();
            for (size_t i = 0; i < results.size(); i++) {
                const TestResult& t = results[i];
                if (i > 0) list += ",";
                list += "{\"no\":" + to_string(t.no) + ",\"name\":" + quoted(t.name) +
                        ",\"input\":" + quoted(t.input) + ",\"expected\":" + quoted(t.expected) +
                        ",\"actual\":" + quoted(t.actual) + ",\"pass\":" + (t.pass ? "true" : "false") + "}";
            }
            out = reply(true, "Tests run.", ",\"tests\":" + list + "]");

        } else if (cmd == "TIMING") {
            string list = "[";
            vector<TimingRow> rows = runTiming();
            for (size_t i = 0; i < rows.size(); i++) {
                const TimingRow& r = rows[i];
                if (i > 0) list += ",";
                list += "{\"n\":" + to_string(r.n) + ",\"runs\":[" + num(r.runs[0]) + "," +
                        num(r.runs[1]) + "," + num(r.runs[2]) + "],\"mean\":" + num(r.mean) + "}";
            }
            out = reply(true, "Timing done.", ",\"timing\":" + list + "]");

        } else {
            out = reply(false, "Unknown command.");
        }

        cout << out << "\n" << flush;
    }
    return 0;
}
