# Viva cheat-sheet: T3 Priority-Based Message Scheduling

**One sentence:** a singly linked list kept sorted by insertion sort, so the head is always the next packet to send; ties are broken by arrival number so equal priorities stay FIFO.

| Question | Answer |
|---|---|
| Why a linked list? | O(1) transmit (unlink head), O(1) peek, insert by pointer change with no shifting. |
| How is FIFO kept for ties? | `goesBefore(a,b)`: higher priority first, else smaller `seq` (arrival number). A new packet lands after all older equals. |
| What does `insertSorted` do? | 4 cases: empty / beats head / not better than tail (append) / walk to position. |
| Why a tail pointer? | Packets not better than the last one append in O(1). |
| Complexity of one insert? | Best O(1), average and worst O(n). Building n packets: best O(n), average/worst O(n^2). |
| Exact comparison counts? | Best 2n-2, worst n(n+1)/2-2 (verified at n=5000: 9,998 and 12,502,498). |
| Transmit / peek / cancel / change priority? | O(1) / O(1) / O(n) / O(n). |
| Space? | O(n) nodes, O(1) extra. |
| Why repeat the build R times when timing? | The Windows clock here ticks every ~2 ms; builds take 10-50 us, so we time a batch of >= 50 ms and divide by R. |
| Why is worst-case time growth above 25x for 5x data? | Comparisons grow exactly 25x; the extra is most likely cache effects and noise (R is 1-2 at n=5000). |
| Use in a real router? | No: a heap (O(log n)) or one FIFO queue per priority level (O(1)) scales better. Linked list chosen because the lab asks for it and it is stable and easy to inspect. |
| Weakness? | Starvation of low priorities; fix with aging. |
| Subtle point in `changePriority`? | It keeps the original `seq`, so promote-then-demote returns the packet to its original place (TC12). |

Build/run: `g++ -O2 -std=c++17 priority_scheduler.cpp -o scheduler`, then `scheduler`, `scheduler --selftest`, `scheduler --bench`.
