This file keeps track of my thought processes as I'm working so that 
I don't get completely lost on what I was doing last coding session when I look at the codebase after 2 weeks of inactivity.


# Entry 1
Looking back at the code now after a couple of days, I'm working on the `history.c` test module. 
There is a `use-after-free` that ASAN keeps complaining about in the 
`createTwoFinishedStrokes` -> `createStroke` -> `USQ_enqueue` function trace. 
This happens when `createStroke` is called twice in that function. 


The free happens in `USQ_drain` -> `USQ_dequeue` -> `free`. 


The use-after-free happens when `UCSList_find_entry()` gives an entry pointing to a stroke already dequeued and freed by `USQ_drain`?


Perhaps I just need to delete the entry in `USQ_drain` to get rid of this error.


Adding this near the end of the `USQ_dequeue` function right before freeing the UCS
```c
UCSEntry *ucs_entry = UCSList_find_entry(...);
if (ucs_entry != NULL) {
  UCSList_remove_entry(...);
}
```
this might not actually be correct since when dequeueing you probably need to update the entry to the 
UCS pointed to by the currently dequeued UCS rather than outright deleting the entry, but i'm hoping we 
can fix that issue through testing now that ASAN is happy.


# Entry 2
Wrote a few tests that focus on basic stuff
`createUnfinishedStroke()` -> passes
`createFinishedStroke()` -> passes
`createTwoUnfinishedStrokes()` -> fails 
`createTwoFinishedStrokes()` -> 

creatTwoUnfinishedStrokes failes because after adding the second UCS which becomes 
the active one, I check the player_index attached to it and get 48830 instead of 2, UINT16_MAX is 65535 
so its not that either.

Figured out where the bug was, fixed it.

# Entry 3

Currently I'm trying to think of possible combinations to test, 
realistically, there are the possible scenarios ranked in terms of complexity

## 1 Player
### Case 1
P1: startStroke()

### Case 2
P1: startStroke()
P1: endStroke()

### Case 3
P1: startStroke()
P1: endStroke()
P1: startStroke()

### Case 4
P1: undo()  # does nothing
P1: redo()  # does nothing
P1: startStroke()
P1: endStroke()
P1: undo()
P1: redo()
P1: undo()
P1: undo()  # does nothing
P1: redo()
P1: redo()  # does nothing

### Case 5
P1: startStroke()
P1: undo()  # shouldnt do anything because endStroke() hasnt been called yet
P1: redo()  # shouldnt do anything because endStroke() hasnt been called yet

## 2 Players
### Case 1A
P1: startStroke()
P2: startStroke()

### Case 2A
P1: startStroke()
P1: endStroke()
P2: startStroke()
P2: endStroke()

### Case 2B
P1: startStroke()
P2: startStroke()
P1: endStroke()
P2: endStroke()

### Case 2C
P1: startStroke()
P2: startStroke()
P2: endStroke()
P1: endStroke()

### Case 3A
P1: startStroke()
P1: endStroke()
P2: startStroke()
P1: startStroke()

### Case 3B
P1: startStroke()
P2: startStroke()
P1: endStroke()
P1: startStroke()

### Case 4A
P1: undo()  # does nothing
P1: redo()  # does nothing
P2: undo()  # does nothing
P2: redo()  # does nothing
P1: startStroke()
P1: endStroke()
P2: startStroke()
P2: endStroke()
P1: undo()
P1: redo()  # does nothing
P1: undo()
P1: undo()  # does nothing
P1: redo()
P1: redo()  # does nothing
P2: undo()
P2: redo()  # does nothing
P2: undo()
P2: undo()  # does nothing
P2: redo()
P2: redo()  # does nothing

### Case 4B
P1: undo()  # does nothing
P1: redo()  # does nothing
P2: undo()  # does nothing
P2: redo()  # does nothing
P1: startStroke()
P1: endStroke()
P1: undo()
P1: redo()  # does nothing
P1: undo()
P1: undo()  # does nothing
P1: redo()
P1: redo()  # does nothing
P2: startStroke()
P2: endStroke()
P2: undo()
P2: redo()  # does nothing
P2: undo()
P2: undo()  # does nothing
P2: redo()
P2: redo()  # does nothing

### Case 5A
P2: startStroke()
P2: undo()  # shouldnt do anything because endStroke() hasnt been called yet
P2: redo()  # shouldnt do anything because endStroke() hasnt been called yet
P1: startStroke()
P1: undo()  # shouldnt do anything because endStroke() hasnt been called yet
P1: redo()  # shouldnt do anything because endStroke() hasnt been called yet

### Case 5B
P2: startStroke()
P1: startStroke()
P2: undo()  # shouldnt do anything because endStroke() hasnt been called yet
P2: redo()  # shouldnt do anything because endStroke() hasnt been called yet
P1: undo()  # shouldnt do anything because endStroke() hasnt been called yet
P1: redo()  # shouldnt do anything because endStroke() hasnt been called yet

# Entry 4

I'm still working on the syncing of the strokes between the server and clients connected to it.

Currently the server stores the authoraatative state.
It streams the strokes and entries and starting_refs to clients. 
But only for committed strokes.
For uncommitted strokes, nothing is implemented yet.
I think it should be implemented by just streaming the HistoryManager commands in the proper order back to the newly joined client.
So that this client can reconstruct the USQ state appropriately.
It should be incredibly fast to do that given that HM_addPoint doesnt even need to be thread-safe.

On the topic of thread safety, nothing like that is implemented yet.
This issue must be tackled before actual real time (simeltanous) drawing is properly supported.
