# A slice of the loop can play on its own

Superseded by docs/adr/0009: SIZE and START are gone, and each lane has markers for the part of it that plays (docs/adr/0010).

Two controls pick a **slice** of the loops to play instead of the whole loop. **SIZE** cuts a loop into 1, 2, 4, 8 or 16 equal slices, and **START** says where, in sixteenths of the loop; the slice is the one that holds that sixteenth. The slice repeats in step with the song, as if it were a loop of its own that started at the song's first bar, so going back to the whole loop lands exactly where the whole loop would have been. At 1/8 and 1/16 it works as a stutter.

- The setting belongs to the whole device, not to each **loop**: selecting another loop plays the same slice of it. It is a live control, like a filter, and it can be automated and mapped with Remote.
- A change is heard at once. The old slice fades out over the anti-click fade while the new one fades in, as when another loop is selected.
- An **overdub** goes onto the slice that is heard, so that each repeat adds again and what you hear is what is recorded; the rest of the loop is left alone. A **take** always fills the whole loop, since an empty loop has nothing to slice; its slice is heard once the take has ended.
- The **display** shades the parts of the loop outside the slice, and the playhead goes round the slice.
- Only the panel, automation and Remote change the slice for now. Doing it from the Launchpad would need a new Launchnik control message, and those are frozen (docs/adr/0007).

## Considered options

- **Free start and length**, in beats, anywhere in the loop. A slice could then be an odd length, three beats say, and drift against the bars.
- **Selecting on the display** with the mouse. Pleasant, but harder to automate; it could come on top of SIZE and START later.
- **A slice for each loop**, remembered with it. More like editing than playing, and eight times the settings to show.
- **Recording the full loop while a slice plays**, at the song position. Most of what was played would only be heard after going back to the whole loop.
- **Waiting for the next beat** or the end of the slice before a change is heard. Tighter by hand, but slow to play live.
