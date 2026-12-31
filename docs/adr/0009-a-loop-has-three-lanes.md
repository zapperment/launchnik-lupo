# A loop has three lanes

Each loop has three **lanes** that play together. The **take** goes into lane 1, and each **overdub** into the next empty lane; once all three hold audio, an overdub is added to the **selected lane**. Clicking a lane's number on the display selects it for the next recording instead, also if it holds audio already. Each lane is **reversed**, **muted** and **soloed** on its own, with buttons beside its waveform.

This takes the place of the **slice** (docs/adr/0008) and of a reverse switch for the whole device, which was tried first. That switch turned everything round at once, so an overdub made in reverse changed places with what it was played over when the switch went off. It worked, but it was too hard to predict while playing.

- The settings belong to the loop: another loop has its own, a **clear** resets them, undoing the clear brings them back, and a **duplicate** copies them.
- A reversed lane stays in step with the song: the loop's end is heard where its start would be, so that it starts on the bar, and turning it back lands where it would have been. The change is heard at once, with the anti-click crossfade, except in a lane being recorded into, where it waits for the recording to end.
- What is recorded into a reversed lane is recorded backwards, so that it is always heard the way it was played.
- Mute and solo follow Launchnik's: several lanes can be soloed, and a soloed lane is heard even if it is muted. They do not stop recording into a lane.
- **UNDO** takes back the last recording from its lane and leaves the other lanes alone. After undoing an overdub, the next one goes into the same lane.
- A lane's CLEAR button empties that lane alone and resets its settings, as a step that **UNDO** takes back. It fades out first, and recording stops, as with Launchnik's clear. Without it, an overdub that UNDO no longer reaches could only be removed with the whole loop. Launchnik is not told, so its clip stays when the last lane is cleared.
- Launchnik and the Launchpad do not know about lanes; picking the next empty one without being asked is what makes them work from there.

## Consequences

- The realtime code may only write its own properties, so it could not reset settings that are saved in the song. It keeps them itself, and the buttons only report clicks. The settings are therefore not saved, like the loops themselves (docs/adr/0003), and automation and the Combinator press the buttons rather than set the settings: what a press of REV, MUTE or SOLO does depends on how the lane was.
- An overdub in a lane of its own keeps its memory, where before it was added to the loop. A device holds up to 24 lanes, and has 32 memory slots.

## Considered options

- **A lane for every overdub**, without a limit. Harder to follow, no room on the display, and no bound on memory.
- **Always recording into the selected lane.** It takes a click on the panel before every overdub, which the Launchpad cannot give.
- **Settings for the whole device**, the same in every loop. Lane 2 can be a guitar in one loop and a voice in the next.
- **Turning round on the spot**, like a record. Smoother at that moment, but the loop would no longer start on the bar.
