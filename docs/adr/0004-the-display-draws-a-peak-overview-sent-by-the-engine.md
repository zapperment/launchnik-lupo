# The display draws a peak overview sent by the engine, in C++

The front panel and the audio engine are separate, and when Reason is ReWired to another host they run in separate processes, so the **display** cannot read a **loop**'s audio. The realtime code therefore keeps a small overview of each loop, a peak value of one byte per display column, about 400 per loop. It has two layers, the loop without an overdub that is still the **step** and that overdub, so that the display can show it in a colour of its own. It fills the overview in as it records and sends it to the display in realtime strings, at most every 25 ms per string, with the playhead as a number. The display is drawn in C++ (`JBox_Export_Draw`) rather than in Lua, for transparency, glow and animation.

## Considered options

- **A Lua display**, as Rec'n'Run's. Simpler and also anti-aliased, but without transparency, images or animation.
- **Working out the overview from the loop when needed.** Scanning 25 MB in the realtime code would cost too much in a single batch. For the same reason the realtime code keeps a copy of the overview with the copy that **UNDO** goes back to.
