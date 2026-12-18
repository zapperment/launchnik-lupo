# Lupo remembers one step

**UNDO**, and Launchnik's **undo message** from a double-tap on the Launchpad's clear button, undo the **step**: the newest change, a **take**, an **overdub**, a **clear** or what a **duplicate message** copied, on whichever **loop** it was. This is what Rec'n'Run's undo covers, so the Launchpad works the same for both: a bad take, a wrong overdub or an accidental clear in the middle of a jam is one double-tap away from being undone. But Rec'n'Run remembers up to 16 steps, and Lupo only one. A pattern of notes is a few kilobytes, and a loop of audio can be 25 MB. One level of undo is what looper pedals offer.

Each step costs at most one loop of memory, which the device holds until the next change takes the step's place:

- After a take, nothing: undo empties the loop.
- After an overdub, a copy of the loop as it was, made when the overdub starts.
- After a clear, the cleared loop's own memory, which is given back only once the clear is no longer the step.
- After a duplicate, the destination's old memory, which the copy does not overwrite but replaces.

## Consequences

- Undoing while recording goes on discards what was recorded so far, and recording carries on to its normal end, as in Rec'n'Run, so a performer can try again without stopping.
- A loop being overdubbed needs twice its memory, so the realtime controller makes the copy's native object when Launchnik's **record message** says armed, as for a take.
- There is no KEEP, on the panel or the Launchpad: the next change takes the step's place.
- If Rec'n'Run's undo changes, Lupo's should follow, apart from the number of steps.
