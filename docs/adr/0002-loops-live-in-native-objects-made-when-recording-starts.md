# Loops live in native objects made when recording starts

A rack extension cannot define DSP buffers of its own, and its realtime code must not allocate memory, so the audio of each **loop** lives in a read-write native object. The realtime controller asks for one when a **take** is about to start into an **empty** loop, sized for the loop's **length** at the current sample rate. Its memory is given back once a **clear** of the loop is no longer the **step**, since until then UNDO can bring the loop back. An empty Lupo thus takes almost no memory, and a loop costs what it holds: 16 bars at 60 BPM, 48 kHz stereo is about 25 MB, so eight such loops take about 200 MB.

A test device in Recon (local build) made native objects of up to 2 GB, four at once, without a failure. Making one took about 0.25 ms per MB, so about 6 ms for a 25 MB loop. Recon sets no limit but the computer's memory. Whether Reason's u45 runtime does the same is still to be checked.

## Considered options

- **Eight loops of 16 bars made in advance.** No allocation at the moment of recording, but every Lupo would take 200 MB or more from the start, and much more at high sample rates.
- **Rejecting loops longer than 8 bars**, to keep memory down. The test showed it is not needed.

## Consequences

- The realtime controller may only listen to properties that cannot be automated, so the request for a native object comes from a property that the realtime code sets when Launchnik's **record message** says armed, not from a knob.
- A change of sample rate needs the loops' native objects to be made again.
