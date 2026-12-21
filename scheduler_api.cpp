// scheduler_api.cpp
// Lets the web page use the real C++ scheduler.
// It reads one command per line from stdin (fields separated by TAB)
// and writes one JSON line per command to stdout.
// Each reply has "console": the exact text the console menu would print.
// The Python bridge (server.py) is the only thing that talks to it.

#include "packet_queue.h"

// Build the JSON reply. `console` is the text shown in the page's console box.
string reply(bool ok, const string& console, const string& extra = "") {
    return string("{\"ok\":") + (ok ? "true" : "false") +
           ",\"console\":" + quoted(console) +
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
        ostringstream buf;      // everything the action would print goes here
        string out;

        if (cmd == "QUIT") {
            break;

        } else if (cmd == "STATE") {
            out = reply(true, "");

        } else if (cmd == "ADD") {                       // ADD, priority, sender, message
            int priority = 0;
            if (f.size() < 4 || !toInt(f[1], priority)) {
                buf << "Priority must be a whole number from 1 to 10.\n";
                out = reply(false, buf.str());
            } else {
                int walked = addPacket(buf, priority, f[2], f[3]);
                if (walked < 0) out = reply(false, buf.str());
                else out = reply(true, buf.str(),
                                 ",\"id\":" + to_string(nextId - 1) + ",\"walked\":" + to_string(walked));
            }

        } else if (cmd == "SEND") {
            bool ok = sendNextPacket(buf);
            out = reply(ok, buf.str());

        } else if (cmd == "SENDALL") {
            int sent = sendAllPackets(buf);
            out = reply(sent > 0, buf.str());

        } else if (cmd == "PEEK") {
            bool ok = peekPacket(buf);
            out = reply(ok, buf.str(), ok ? ",\"packet\":" + packetJson(head) : "");

        } else if (cmd == "SHOW") {
            showQueue(buf);
            out = reply(true, buf.str());

        } else if (cmd == "SAMPLE") {
            loadSamples(buf);
            out = reply(true, buf.str());

        } else if (cmd == "CANCEL") {                    // CANCEL, id
            int id = 0;
            if (f.size() < 2 || !toInt(f[1], id)) {
                buf << "Enter a valid packet ID.\n";
                out = reply(false, buf.str());
            } else {
                out = reply(cancelPacket(buf, id), buf.str());
            }

        } else if (cmd == "PRIO") {                      // PRIO, id, new priority
            int id = 0, priority = 0;
            if (f.size() < 3 || !toInt(f[1], id) || !toInt(f[2], priority)) {
                buf << "Enter a valid packet ID and priority.\n";
                out = reply(false, buf.str());
            } else {
                int walked = changePriority(buf, id, priority);
                out = reply(walked >= 0, buf.str(),
                            walked >= 0 ? ",\"id\":" + to_string(id) + ",\"walked\":" + to_string(walked) : "");
            }

        } else if (cmd == "TESTS") {
            vector<TestResult> results = runTests();
            printTests(buf, results);
            string list = "[";
            for (size_t i = 0; i < results.size(); i++) {
                const TestResult& t = results[i];
                if (i > 0) list += ",";
                list += "{\"no\":" + to_string(t.no) + ",\"name\":" + quoted(t.name) +
                        ",\"input\":" + quoted(t.input) + ",\"expected\":" + quoted(t.expected) +
                        ",\"actual\":" + quoted(t.actual) + ",\"pass\":" + (t.pass ? "true" : "false") + "}";
            }
            out = reply(true, buf.str(), ",\"tests\":" + list + "]");

        } else if (cmd == "TIMING") {
            vector<TimingRow> rows = runTiming();
            printTiming(buf, rows);
            string list = "[";
            for (size_t i = 0; i < rows.size(); i++) {
                const TimingRow& r = rows[i];
                if (i > 0) list += ",";
                list += "{\"n\":" + to_string(r.n) + ",\"runs\":[" + num(r.runs[0]) + "," +
                        num(r.runs[1]) + "," + num(r.runs[2]) + "],\"mean\":" + num(r.mean) + "}";
            }
            out = reply(true, buf.str(), ",\"timing\":" + list + "]");

        } else {
            out = reply(false, "Unknown command.\n");
        }

        cout << out << "\n" << flush;
    }
    return 0;
}
