# Loops are not saved with the song yet

Native objects are not saved with the song, so in the first version the **loops** are gone when the song is closed. To keep what was played, the user records Lupo's mix channel onto an audio track by choosing it as the track's recording source. Reason can do that already, and for live use it is enough. Lupo therefore has no KEEP button yet: in Rec'n'Run, KEEP saves recordings into the song, and Lupo gets one once saving is worked out, so that it means the same in both.

## Considered options

- **Saving loops in string properties**, as Rec'n'Run saves its patterns and as Warp Looper does. A 16-bar loop is about 25 MB, and realtime strings are small and may be written only every 25 ms, so saving would take minutes and every song would grow by hundreds of megabytes.
- **Sampling into user samples** with the host's `start_sampling`, since user samples are saved with the song. It records from Reason's single sampling input, with no documented way to stop it at the end of a loop or to trim it to the loop. Worth looking into for a later version.

## Consequences

- Saving is the first big feature after the first version. It matters most when Lupo sits on the master and a song is built out of its loops section by section, so the README warns about it.
