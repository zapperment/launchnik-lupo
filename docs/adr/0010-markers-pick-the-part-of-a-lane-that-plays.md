# Markers pick the part of a lane that plays

Each **lane** has a start and an end **marker**, dragged with the mouse on its waveform. They snap to **GRID**, a knob from a bar down to a 32nd note, and the part between them repeats. It repeats at its own length, in step with the song, and does not start again with each round of the loop. On a grid of sixteenths of the loop, a part of three steps therefore shifts against the other lanes and meets them again after three rounds, which gives syncopation and polyrhythms, while one of 1, 2, 4 or 8 steps sounds the same in every round.

- The markers belong to the lane of the loop, like its other settings (docs/adr/0009): a clear resets them, and a duplicate copies them.
- While a marker is dragged, the part that played goes on, and the display shows the part as it will be. The change is made when the marker is dropped: changing at every step on the way made the sound stutter.
- The new part takes over when the old one has finished its repeat, and starts from its own beginning, with the anti-click crossfade; until then the display shows its markers in white. In a loop that does not play it takes over at once. A part that does not fit the loop is counted from where it took over. One that does fit keeps to the bars, so that the whole loop is never out of step with the song: it takes over where it would start, which cuts the last repeat of a part that did not fit short.
- In a lane being recorded into, it waits for the recording to end first.
- Where the part starts again, it fades over, just as shortly, from what comes after its end, since a cut in the middle of a sound would click at every repeat.
- What is recorded onto a lane goes onto the part that plays, so that what you hear is what is recorded. Each repeat adds to it. A new overdub usually goes into an empty lane, whose markers are at its ends.

## Consequences

- The realtime code keeps the markers, and the display may only write properties that belong to the document. So the display writes a request, which the realtime code carries out. Requests are not saved, but each drag is an entry in Reason's undo list. Undoing it brings back the request before it for that lane, which is not always where the markers were.

## Considered options

- **Starting the part again with each round of the loop**, its last repeat cut short. Built first, as the more predictable of the two, but in use the restart broke up the rhythm. It could become a setting of a lane later.
- **Knobs for size and start**, as before. Only fixed sizes, and six knobs for three lanes.
- **A grid of a fixed number of steps in the loop**, sixteen at first. A step was a sixteenth note in a loop of one bar and a whole bar in one of sixteen.
- **Markers anywhere**, without snapping. Hard to place in time by hand.
