# Viva notes

## One-minute explanation
There are 10 linked lists, one for each priority (1 to 10). Each has a head and a tail pointer. A new packet joins at the tail of its list. To send, take the head of the highest non-empty list. A packet that waits through 3 sends moves up one list (aging).

## Questions you are likely to get

**Why 10 lists and not one sorted list?**
One sorted list must walk past the packets ahead to insert (O(n)). With one list per priority, adding is O(1). At 1000 packets this was about 10 times faster in our run.

**Where is insertion sort? The project says "linked list + insertion sort".**
Our first design was the sorted list built by insertion sort. It is still in the code, `sortedInsert`, and the timing experiment compares it with the new design. Say this openly if asked.

**What does the tail pointer do?**
It points to the last node, so we link a new node there without walking. When the last node is cancelled, the tail moves back to the one before (test TC5).

**What is starvation and how is it fixed?**
A low-priority packet waits forever while urgent ones keep coming. Aging raises its priority the longer it waits (tests TC6 and TC7).

**Why does aging only check the head of each list?**
Each list is in joining order, so the head has waited longest. If the head is not old enough, nobody behind it is.

**Is FIFO still kept?**
Yes within a queue: first to join, first to leave. A packet that ages joins the back of the higher queue, behind packets already there.

**Is send really O(1)?**
Removing the head is O(1). One send may age several packets, up to n. Each packet can age at most 9 times, so the cost is O(1) amortised (averaged).

**What is the downside of aging?**
An old low-priority packet can be sent before a new, more important one.

## Complexity
| Operation | Cost |
|---|---|
| Add | O(1) |
| Send next | O(1) amortised |
| Cancel / change priority | O(n) |
| Show / send all | O(n) |
| Space | O(n) |

## Functions to know
`insertPacket`, `popFront`, `highestLevel`, `takeOutPacket`, `agePackets`, `sendNextPacket`, `runTests`, `runTiming`.
