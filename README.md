# Launchnik Lupo

Audio looper effect for Reason, a companion to the [Launchnik](https://github.com/zapperment/launchnik) rack extension. Lupo records audio into eight loops, overdubs onto them and plays them back in step with the song, controlled from Launchnik and a Launchpad as [Launchnik Rec'n'Run](https://github.com/zapperment/launchnik-recnrun) is.

Lupo is in development. This README describes what the first version is meant to do; see [GLOSSARY.md](GLOSSARY.md) for the words used and [docs/adr](docs/adr) for the decisions behind them.

## Connecting Lupo to Launchnik

Give Lupo a Launchnik track of its own, not one shared with a Rec'n'Run, and make it live, since Launchnik's record mode only offers clips on live tracks:

- the track's output A, in Rec'n'Run mode, to Lupo's PATTERN SELECT input, so that clip row 1 selects loop 1, row 2 loop 2, and so on;
- the track's control output to Lupo's CONTROL input.

Tracks are columns and scenes are rows: a scene button launches row n on every track, so the patterns of a Rec'n'Run on one track and the loops of a Lupo on another start together, while record mode records into one clip, on one track, at a time.

## Where to put Lupo

Lupo works wherever audio passes through it. With THRU on, as in a new device, you hear what comes in along with the loops; with THRU off, you hear the loops alone.

1. **As an insert on one instrument or audio track**, to loop that one source, like a looper pedal: a guitar, a vocal, a synth. Reason cables Lupo this way when you add it after an instrument.
2. **As an insert on a bus**, a mix channel that several channels are routed to, to loop a group such as the drums.
3. **As an insert on the master**, to loop the whole mix: record a section into a loop, stop the tracks that played it, build the next section on top and record that into the next loop, so that the scenes end up launching your song section by section. Put Lupo first in the master's insert chain, before any compressor or limiter, so that the loops are processed once, not twice.

Lupo records what comes in before it, and adds its loops after that, so a loop that plays is never recorded into the next one.

When Lupo follows an instrument that a Rec'n'Run plays, a loop recorded from it holds the Rec'n'Run's notes as audio. Stop the Rec'n'Run's track afterwards, or you hear them twice.

## Loops are not saved yet

The first version keeps its loops only while the song is open: they are gone when it is closed. To keep what you played, record Lupo's mix channel, or the master, onto an audio track by choosing it as the track's recording source. Saving loops with the song comes in a later version.
