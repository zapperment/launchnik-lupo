# A lane can moonwalk

Each **lane** has a MOONWALK button next to REV. While the **loop** plays, the lane plays backwards for as long as it is held, and the stretches played that way repeat with every round of the loop: its **moonwalk**. The first press begins a new moonwalk in place of the old one, and presses are taken for one round of the loop from there. A click on REV removes the moonwalk.

- A press is heard at once, and its stretch is kept between the nearest lines of **GRID**, so it is in time from the next round on. A short press is one step of the grid. A stretch can go on past the end of the loop.
- Someone playing along easily presses once too often, on the first press's place again. That press is ignored rather than taken for a new moonwalk.
- The moonwalk follows the loop, also when the lane's **markers** pick a shorter part (docs/adr/0010), so that it stays in time with the other lanes.
- A lane that turns round goes on from the mirrored place in its audio (docs/adr/0009), so its playhead does not go along the moonwalk. The display therefore shows the moonwalk in a row of its own, in time from left to right, with a playhead that follows the loop.
- It belongs to the lane of the loop, like its other settings (docs/adr/0009): a clear removes it, undoing the clear brings it back, and a duplicate copies it. It is not saved.
- What is recorded into a lane with a moonwalk follows it, so that it is heard where and how it was played. Forwards and backwards stretches can use the same audio, so it may be heard in a second place as well. MOONWALK does nothing in a lane being recorded into.
- At most 32 separate stretches are kept.
- A click on a stretch in the row switches it off, or on again. While it is off, it is drawn dim and plays forwards, but it is kept, so that it comes back as it was played. Playing onto one that is off turns it on. Only the panel can do this: a display's clicks cannot be automated.
- A click where there is no stretch adds one, the step of GRID it is in, also in a lane that has no moonwalk yet; the row is therefore there in every lane that holds audio. Stretches that are played become one where they meet, but added ones stay separate, so that each can be switched off again.

## Considered options

- **Tapping**: each tap turned the lane round. Built first, but one had to keep track of what the next tap would do, a single mistake turned the rest of the round the other way, and the button's name, TAP, suggested a tempo.
- **A steady speed**, as with tap tempo. Quicker to set, but always even.
- **Adding presses to the moonwalk** round after round. One mistake would stay until everything was cleared.
- **Only drawing the steps** in the moonwalk's row. Exact, but it is not played. It was added later, beside the button.
