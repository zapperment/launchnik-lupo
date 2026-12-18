# A tempo change plays loops like tape

Each **loop** remembers its **recorded tempo**. When the song tempo differs, the loop is played back faster or slower in proportion, with interpolation, so that it keeps its **length** in bars and stays in step with the song. Like a tape machine, it then sounds higher or lower.

## Considered options

- **Time-stretching**, which keeps the pitch. It is what users might expect, but it is a large piece of signal processing of its own, with audible artefacts. Maybe later.
- **Keeping the speed**, so that the loop no longer fits its bars and drifts out of step with the song and with Launchnik's switch points.
