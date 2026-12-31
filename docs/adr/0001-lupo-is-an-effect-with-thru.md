# Lupo is an effect, with THRU on by default

Lupo is an effect (`creative_fx`) with one stereo audio input, a mono source going into the left socket, and one stereo output. It is not a Player like Rec'n'Run: a Player handles notes, while Lupo records audio, and only effects and helpers have audio inputs. **THRU**, on in a new device, makes the output the input and the **loops** together. Lupo can then sit straight after an instrument in its mix channel, as Reason cables an effect when you add one, and sound like a looper pedal. With THRU off, the output is the loops alone, for a Lupo fed from a mix channel's parallel out that has a mix channel of its own.

## Considered options

- **Loops only on the output, no pass-through.** Simpler, but an effect cabled by Reason's automatic routing would then silence the instrument it follows, and the user would not see why.
- **A dry/wet knob.** It mixes rather than chooses. In a looper there is no "wet" version of the input to blend in, so a switch says what happens more plainly.

## Consequences

- The routing icons on the back panel are mono to mono and true stereo, and the stereo effect routing hint is `true_stereo`.
- Bypass passes the input on unchanged and silences the loops, as for any Reason effect.
- The **input level** sets only what is recorded, not what THRU passes on, so turning it down never makes the live instrument quieter.
