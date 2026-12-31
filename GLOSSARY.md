# Launchnik Lupo

An effect rack extension for Reason that records audio into **loops**, overdubs onto them and plays them back in step with the song, so that a guitarist, a singer or anyone playing an instrument can use Reason like a looper pedal. It is a companion to Launchnik, which selects its loops and controls its recording, so that loops can be recorded from a Launchpad assigned to Launchnik.

## Loops

**Loop**:
One of eight pieces of audio held in the device, each as many bars long as its **length** says, in Reason's current time signature. It keeps in step with Reason's song position, as a Rec'n'Run pattern does: its first bar falls on bar 1 of the song, and again each time its length has gone by. Loop 1 to loop 8 belong to the clips of rows 1 to 8 of the Launchnik track that controls the device.
_Avoid_: Clip (that is Launchnik's word for what a launch button holds), pattern (that is Rec'n'Run's), sample, slot

**Length**:
How many bars a **loop** lasts: 1, 2, 4, 8 or 16. An **empty** loop takes one when a **take** starts into it: the one Launchnik's **length message** brought, or four bars if a click on **REC** started it; a loop that holds audio keeps its own, so an **overdub** lasts as long as the loop, whatever Launchnik's switch interval is.
_Avoid_: Size, switch interval (that is Launchnik's)

**Empty**:
Said of a **loop** that holds no audio. A new device and a song that has just been opened have only empty loops.

**Lane**:
One of the three parts of a **loop**, which play together, each with its own audio and its own settings: its **markers**, **reversed**, its **moonwalk**, **muted** and **soloed**. A **clear** empties all three and resets their settings.
_Avoid_: Track (that is Launchnik's), layer, channel, swimlane

**Selected lane**:
The **lane** of a **loop** that the next recording goes into, shown by its lit number. The device selects the first **empty** one itself, or, if none is empty, the one last recorded into or clicked. A click on a lane's number selects it for the next recording, and a second click leaves the choice to the device again.
_Avoid_: Active lane, armed lane

**Selected loop**:
The **loop** that **REC** records into and **RUN** plays, chosen with the loop buttons 1 to 8, by a control surface or through the **loop input**; whichever changed it last wins. At most one loop is selected at a time, or none.
_Avoid_: Active loop, current loop

## Recording

**Take**:
The first recording into an **empty** **loop**. Started by Launchnik, it starts at one of its switch points and lasts exactly one **length**, after which the loop plays back what was recorded; started by **REC**, it starts with the loop and goes on round after round until the end of the round in which REC is switched off, each round after the first added to what the loop holds.
_Avoid_: First pass, recording (that is what REC does); in Rec'n'Run a take also covers overdubs, here it does not

**Overdub**:
A recording onto a **loop** that already holds audio, into its **selected lane**: what comes in is added to what that lane holds, if anything, round after round for as long as it goes on. Started by Launchnik, it lasts one **length**, unless Launchnik's overdub function is on for the track, in which case it goes on until recording is stopped; started by **REC**, it goes on until REC is switched off.
_Avoid_: Layer, sound-on-sound, dub

**Step**:
The newest change of a **loop**: a **take**, an **overdub**, a **clear** or what a **duplicate message** copied. Everything from one start of recording to its end is one step. The device remembers one step, the newest of all its loops; the next change takes its place. Only it can be undone.
_Avoid_: Last recording, history, layer

**REC**:
The button that records into the **selected loop** while the device is **running**: a **take** if the loop is **empty**, an **overdub** if not. A click starts recording, and it goes on until REC is switched off. An overdub starts and ends on the next bar, as with Rec'n'Run's REC; a take waits for the start of its loop, and ends at the end of a round, so that it is complete. It flashes while it waits, to start or to end, and the display counts down the bars. Automation and the Combinator switch it on or off rather than click it; the button does not move their switch. Launchnik's **record message** switches REC on and off too. If another loop is selected while REC is on, recording carries on there, as a new **take** or **overdub**.
_Avoid_: Arm, record mode

**UNDO**:
The button that undoes the **step**, leaving its **loop** exactly as it was before it: **empty** again after a **take**, without the overdub after an **overdub**, back after a **clear** or a **duplicate message**. Launchnik's **undo message** does the same. Undoing while recording goes on discards what was recorded so far, and recording carries on. Once undone, there is nothing more to undo until the next change.
_Avoid_: Revert, discard, Reason's undo

**Clear**:
Emptying a **loop**, or one of its **lanes**. Launchnik's **clear message** empties the loop, together with Launchnik's clip. A lane's CLEAR button empties that lane and resets its settings, and the other lanes play on; clearing the last lane that holds audio empties the loop, but Launchnik's clip stays, since the device cannot tell Launchnik. It is a **step**, so **UNDO** brings the loop or lane back.
_Avoid_: Erase, delete

## Playing

**Running**:
Said of the device while it plays the **selected loop**. It starts and stops with Reason's transport, and **RUN** starts or pauses it on its own.
_Avoid_: Playing (that is Reason's transport)

**RUN**:
The button that shows whether the device is **running**. A press starts it while Reason is stopped, to hear or record a **loop** on its own, from its first bar at the song tempo, and pauses it while Reason plays; the next transport start runs it again. While it is paused, the loops are silent and **THRU** still passes the input on.
_Avoid_: Play, start

**Recorded tempo**:
The song tempo at the moment a **loop**'s **take** started. When the song tempo differs from it, the loop plays faster or slower, higher or lower, like a tape, so that it stays as many bars long.
_Avoid_: Original tempo, loop tempo

**THRU**:
The switch that decides whether the audio coming in is heard along with the **loops**: on, the device's output is its input and its loops together, as a looper pedal's is; off, the output is the loops alone. It is on in a new device.
_Avoid_: Dry, pass-through, monitor

**Markers**:
The start and end of the part of a **lane** that plays, dragged on its waveform; they snap to what **GRID** says. When they are moved while the lane plays, the new part takes over once the old one has finished. The part repeats at its own length, in step with the song, so one that does not fit the loop a whole number of times shifts against the other lanes, for syncopation. What is recorded onto a lane that holds audio goes onto the part between its markers.
_Avoid_: Slice, region, loop points, locators

**GRID**:
The knob that says what dragged **markers** snap to: a bar, or a half, quarter, eighth, sixteenth or 32nd note. It is the same for all **loops**, and turning it leaves markers where they are.
_Avoid_: Snap, quantise, resolution

**Reversed**:
Said of a **lane** that plays backwards, switched with its REV button. It stays in step with the song: the loop's end is heard where its start would be. What is recorded into a reversed lane is heard the way it was played for as long as the lane is reversed.
_Avoid_: Backwards mode, direction

**Moonwalk**:
The stretches of a **loop** that one of its **lanes** plays backwards while the loop walks on, repeated with every round. It is played with the lane's MOONWALK button while the loop plays: the lane is **reversed** for as long as the button is held. The first press begins a new moonwalk in place of the old one, and presses are taken for one round from there. Stretches snap to **GRID**, and a click on one on the display switches it off, so that it plays forwards but stays, or on again; a click beside them adds one, a step of **GRID** long. The moonwalk works the lane's REV switch, and a click on REV removes it. It follows the loop, not the part between the **markers**.
_Avoid_: Reverse rhythm, reverse pattern, gate, tap, hold

**Muted**, **soloed**:
Said of a **lane**, switched with its MUTE and SOLO buttons. While any lane of the **loop** is soloed, only the soloed ones are heard, muted or not; otherwise all but the muted ones are. Several lanes can be muted or soloed at once, as Launchnik's tracks can.
_Avoid_: Silenced, isolated

**Input level**:
How loud the incoming audio is recorded. It does not change what **THRU** passes on.
_Avoid_: Input volume, gain

**Loop level**:
How loud the **loops** are played back.
_Avoid_: Loop volume, output volume

**Display**:
The screen on the front panel that shows the **selected loop**: its waveform, with an overdub that is still the **step** in a colour of its own, the bars of its **length**, the playhead, and a line naming the loop, its length and whether it plays, records a **take** or **overdub**s.
_Avoid_: Screen, waveform view

## Launchnik

**Control input**:
The jack on the back panel, captioned CONTROL, that receives Launchnik's control output: the **record message**, **length message**, **duplicate message**, **clear message** and **undo message** of the track that controls the device. It carries Poly CV.
_Avoid_: Live input, arm record input

**Loop input**:
The jack on the back panel, captioned PATTERN SELECT, through which Launchnik's output A in Rec'n'Run mode chooses the **selected loop**: clip row 1 chooses loop 1, row 2 loop 2, and so on.
_Avoid_: Pattern input (that is Rec'n'Run's), loop CV in

**Record message**:
What Launchnik sends on its control output when it records into a clip of the track: armed when the clip is picked, record at the switch point at which recording starts, and stop at the one at which it ends. Record starts a **take** or an **overdub** in the **loop** of the clip's row.
_Avoid_: Record command, trigger

**Length message**:
What Launchnik sends just before each **record message** that starts recording: the length of its switch intervals, which an **empty** **loop** takes as its **length**.
_Avoid_: Length command

**Duplicate message**:
What Launchnik sends when it copies one of the track's clips onto another: a source and a destination **loop**. The destination becomes an exact copy of the source. It is a **step**, so **UNDO** gives the destination back what it held.
_Avoid_: Copy message

**Clear message**:
What Launchnik sends when its clear mode clears one of the track's clips: a **loop**, which is **cleared**.
_Avoid_: Erase message, delete message

**Undo message**:
What Launchnik sends when its clear button is double-clicked, or a Launchpad's double-tapped, to the track of its most recent recording: the device does what a click on **UNDO** does, and nothing if there is no **step**.
_Avoid_: Undo command
