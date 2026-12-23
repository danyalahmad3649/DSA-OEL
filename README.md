# Priority-Based Message Scheduler (DSA Lab 12, Project T3)

> **Version 2: visual web UI.** A separate copy of the original project with a redesigned, animated page (`web-ui/index.html`). The C++ program is unchanged. It uses port 8001, so it can run beside the original.

A message queue where packets are sent by priority, not by arrival order. The packets are kept in a **singly linked list sorted by priority**, so the head of the list is always the next packet to send.

- Priority is 1 to 10. Higher numbers are sent first.
- Packets with equal priority are sent in arrival order (FIFO), because each packet gets an arrival number that breaks ties.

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

The menu has options to add, send, cancel and change the priority of packets, plus option 7 (run the 4 test cases) and option 8 (timing experiment).

## Folder map

| Folder / file | What it is |
|---|---|
| `cpp/priority_scheduler_simple.cpp` | **The program.** All the C++ code is in this one file (about 545 lines). |
| `web-ui/` | The browser interface: `index.html` (the page), `server.py` (small local server, Python standard library only), `run_ui.bat` (build and start). |
| `build/` | Compiled programs made by `run_ui.bat` (`scheduler.exe`, `scheduler_web.exe`). Generated, not source; the folder is gitignored. |
| `report/` | The written report: `Lab12_T3_Report_25MDSWE487_25MDSWE472.pdf` and `.docx`, plus the HTML version (`index.html`). |
| `presentation/` | Presentation slides: `index.html` (open in a browser). |
| `docs/` | `VIVA_NOTES.md` (cheat-sheet of the algorithm, complexity and likely questions). |
| `evidence/earlier-build/` | Test and timing output from an **earlier build** of the program (15 test cases and `--selftest`/`--bench` flags). It does not match the final code, so do not use it for the final numbers. Its screenshots are in `screenshots/`. |
| `archive/first-version/` | The first version of the program, kept for reference. It is not used by the UI or the build. |
| `LICENSE` | License. |

## Algorithm in brief

- **Insert** (`insertPacket`): walk from the head past every packet with equal or higher priority, then link the new packet in. O(n) in the worst case.
- **Send** (`sendNextPacket`): remove the head. O(1).
- **Cancel** (`cancelPacket`): find the packet and unlink it. O(n).
- **Change priority** (`changePriority`): unlink the packet, set the new priority, insert it again. O(n).
- **Space:** O(n) nodes.

The analysis is in `docs/VIVA_NOTES.md` and `report/`. The report lists 4 of 4 tests passing, which matches the current code.

## Notes

- The linked list was chosen because the lab asks for it. A heap or one FIFO queue per priority level would scale better in a real system. `docs/VIVA_NOTES.md` discusses this.
- The lowest-priority packets can wait a long time (starvation). Aging is the usual fix and is not implemented.
