# Lupo follows Launchnik's control messages as Rec'n'Run does

Lupo is cabled to Launchnik exactly as Rec'n'Run is: the track's output A in Rec'n'Run mode goes to the **loop input**, so that clip row n always selects **loop** n, and its control output goes to the **control input**. Lupo understands the messages of Launchnik's ADR 0014 and ADR 0020 as they stand: the **record message**, **length message**, **duplicate message**, **clear message** and **undo message**. It ignores the quantise and bake messages, which mean nothing for audio, and the notes and controllers of the live outputs. The messages are a frozen contract, so Launchnik needs no change for Lupo, and a track cannot tell whether a Rec'n'Run or a Lupo is listening.

## Considered options

- **Messages of Lupo's own.** More freedom, but a change to Launchnik and to its frozen contract, and a second way of doing the same thing.
- **Sharing one Launchnik track between a Rec'n'Run and a Lupo**, through a CV splitter. Every record message would then record notes and audio at once, and clear would clear both.

## Consequences

- Overdubbing until recording is stopped is Launchnik's business: a new per-track function, OVERDUB, on the button under track 1 (Record Arm on the Launchpad), agreed with Patrick on 2026-12-18. With it on, Launchnik does not send stop at the end of the interval for a clip that already holds something. Lupo and Rec'n'Run need no change for it.
- Live control of later playback effects (reverse, half speed and the like) from the Launchpad would need new messages, so for now they are panel controls, open to automation and Remote.
