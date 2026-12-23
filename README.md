# Priority-Based Message Scheduler (DSA Lab 12, Project T3)

> **Version 2.** A separate copy of the original project with a redesigned page and three additions: one queue per priority, tail pointers and aging. It uses port 8001, so it can run beside the original.

A message queue where packets are sent by priority, not by arrival order. There are **10 singly linked lists, one per priority**, each with a head and a tail pointer.

- Priority is 1 to 10. Higher numbers are sent first.
- Packets with equal priority leave in the order they joined the queue (FIFO).
- A packet that waits through 3 sends moves up one priority (aging), so nothing waits forever.

Team: Danyal Ahmad (25MDSWE487) and Muhammad Saad (25MDSWE472), UET Mardan, DSA Lab 12.

## Quick start

**Option 1: browser UI (Windows).** Needs `g++` (MinGW) and Python 3 on the PATH.

1. Double-click `web-ui\run_ui.bat`. It builds the C++ program into `build\` and starts a local server.
2. Open http://127.0.0.1:8001 if it does not open by itself.

The page is a view over the C++ program. Each button press is sent to `build\scheduler_web.exe`, and the reply is shown in the page. Nothing is sent over the internet.

**Option 2: console program.** Run from the `cpp` folder:

```
cd cpp
g++ -std=c++17 -O2 -o ..\build\scheduler.exe priority_scheduler_simple.cpp
..\build\scheduler.exe
```

The menu has options to add, send, cancel and change the priority of packets, plus option 7 (run the 7 test cases) and option 8 (timing experiment).

## Folder map

| Folder / file | What it is |
|---|---|
| `cpp/priority_scheduler_simple.cpp` | **The program.** All the C++ code is in this one file. |
| `web-ui/` | The browser interface: `index.html` (the page), `server.py` (small local server, Python standard library only), `run_ui.bat` (build and start). |
| `build/` | Compiled programs made by `run_ui.bat` (`scheduler.exe`, `scheduler_web.exe`). Generated, not source; the folder is gitignored. |
| `report/` | The written report: `Lab12_T3_Report_25MDSWE487_25MDSWE472.pdf` and `.docx`. |
| `presentation/` | Presentation slides: `index.html` (open in a browser). |
| `docs/` | `VIVA_NOTES.md` (cheat-sheet of the algorithm, complexity and likely questions). |
| `evidence/earlier-build/` | Test and timing output from an **earlier build** of the program (15 test cases and `--selftest`/`--bench` flags). It does not match the current code, so do not use it for the final numbers. Its screenshots are in `screenshots/`. |
| `archive/` | Older material kept for reference: the first program and the old HTML report. Not used by the build. |
| `LICENSE` | License. |

## Algorithm in brief

- **Add** (`insertPacket`): link the packet after the tail of its priority's list. O(1).
- **Send** (`sendNextPacket`): remove the head of the highest non-empty list, then age waiting packets. O(1) amortised.
- **Cancel / change priority**: find the packet by ID, unlink it (and re-add it). O(n).
- **Space:** O(n) nodes.

The analysis is in `docs/VIVA_NOTES.md` and `report/`. All 7 test cases pass.

## Notes

- The earlier design, one list sorted by insertion sort, is kept in the timing experiment (`sortedInsert`) for comparison.
- Cancel and change priority still search the queues.
