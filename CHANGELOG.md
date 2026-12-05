# Changelog

Each version's notes appear on its GitHub Release page.

## 0.13.2

- **The header shows the PR7-T mark alone**, at the left where the word PARAGON was: PARAGON is off every family app's header (the owner's choice). The plug-in's name (how DAWs find it) and the pedal's badge are unchanged.

## 0.13.1

- **CHECK FOR UPDATES works when GitHub is asked too often.** GitHub answers its update address only 60 times an hour per internet connection, and every Paragon app and plug-in on the computer (and PR7-U, which asks for all of them at once) counts against the same 60, so the check stopped at "GitHub answered 403 (asked too often)". When GitHub's API says no, the newest release is now read from GitHub's web pages instead (its page, its files list, and every newer version's notes from its CHANGELOG.md), which that limit doesn't cover (`Updates.cpp`, the family's copy).

## 0.13.0

**CHECK FOR UPDATES: PR7-T can update itself.**

- **CHECK FOR UPDATES** on SETTINGS (in ABOUT) asks GitHub whether a newer PR7-T is out. It says UP TO DATE, or "0.14.0 IS READY" with what's new in every version since yours, and three choices: **UPDATE**, **DOWNLOAD ONLY** or **LATER**.
- **UPDATE** downloads the new version (with a progress bar and CANCEL) and installs it **when you close your DAW**. A plug-in can't replace itself while the DAW has it loaded (Windows locks the file), so a small helper waits for the DAW to close, then copies the new `Paragon PR7-T.vst3` over the old one. On Windows that helper is a small black window: leave it open until you've closed your DAW. Nothing restarts on its own; open your DAW again afterwards. Your presets are kept.
- **DOWNLOAD ONLY** downloads and unpacks it (into Documents\Paragon\Paragon PR7-T\Updates) for you to copy by hand.
- **If PR7-T can't write to your VST3 folder** (`C:\Program Files\Common Files\VST3` needs administrator rights), it says so and opens the downloaded folder, so you can copy `Paragon PR7-T.vst3` across yourself (Windows asks for permission).
- **A quiet check** when PR7-T's window opens, at most once a day: a newer version only lights the key (UPDATE READY), nothing pops up. **CHECK ONCE A DAY** beside the key turns it off.
- **After an update,** the next time PR7-T opens it says "UPDATED TO 0.14.0" once. If the copy didn't happen, it says so and points to `update log.txt`, which says why.
- Only GitHub is asked, with no account and nothing about you or your computer sent. The code is the studio's (PR7-S 0.299.1), shared across the PR7 family.

## 0.12.2

- **DEMO MIDI now plays the demo exactly.** The file from the DECK page's DEMO MIDI button, dropped on the track with that NU SCHOOL preset loaded, plays the preset's demo clip sample for sample (a test checks all twelve).
- **One note per scratch move.** A scratch key held for several moves used to be written as one long note, so the file looked like it held nothing. Now every flare, chirp or crab is its own note, starting where the move starts. The moves sound the same; you can see each one, and move or delete it.
- **Why the old file couldn't match:** the demo clips were rendered with no song running, so the deck's moves ran at 120 BPM while the notes were laid out at 95. In a DAW at 95 BPM the moves run at 95, so no file could match those clips. The clips are now rendered the way a DAW plays the file: the song at 95 BPM. The moves are a little slower than in the first clips. Set your song faster and the whole routine speeds up with it.
- **It needs the preset loaded.** The deck's keys scratch only while that preset's deck is on. On PR7-T's starting preset the same notes just play the synth: long notes. The button's tooltip and a marker in the file now say so.

## 0.12.1

- **DEMO MIDI** on the DECK page: while a NU SCHOOL preset is loaded, a DEMO MIDI button beside HIDE RACK holds its demo routine as a MIDI file. Drag it onto a track in your DAW (or click it to save it) and play it back to hear exactly how the demo was made: which keys drop the needle, which scratch keys play, and for how long each is held.
- The notes are placed in beats, so they sit on your DAW's grid at any tempo (the demo clips were at 95 BPM). The deck's scratches follow the DAW's tempo too, so the notes and the moves always line up.
- The button only shows for the twelve NU SCHOOL presets; other presets have no demo.
- **Fixed:** keys pressed on the on-screen keyboard (and the deck page's key buttons) now start at the very start of the next audio block. Before, a chord clicked at once could start its notes up to a block apart. This also fixes a test that failed now and then on Windows (PR7-K's fix from its 1.2.0).

## 0.12.0

**THE LIVE RECORD, FEEL and DIRT, and NU SCHOOL: twelve nu-metal scratch styles, ready to play.**

- **THE LIVE RECORD**, a third built-in record: the deck scratches whatever the synth just played, with nothing
  loaded or sampled first. PR7-T keeps the last 12 seconds of the synth while a deck is on (the synth itself, before
  its effects, and never a deck, so a deck can't end up scratching its own scratching). **BUILT IN** now steps THE
  HOUSE RECORD, THE NU RECORD, THE LIVE RECORD.
  - The scratch keys land just before the newest note you played (far enough back for a full stroke).
  - DROP 1 replays from your newest note, DROP 2 from the one before, and so on.
  - The strip shows those 12 seconds scrolling, NOW at the right edge; the screen says how far behind the synth the
    needle is. Projects and presets keep it.
- **FEEL and DIRT** (the rack's SCRATCH page), from PR7-K's SCRATCH effect, the "B" clip you chose:
  - **FEEL**: a human hand and a hot mixer. Each scratch starts a few milliseconds late and strokes a little longer
    or shorter, quick through the middle; the sound fades softly as the record slows; the hand's hiss; the mixer
    channel driven hard before the crossfader, so a cut is still clean silence. It stays about as loud as without it,
    and LEVEL still sets the deck's volume.
  - **DIRT** pushes that drive harder, up to four times, with a second fuzz.
  - FEEL is on for new decks. **Projects and presets saved before 0.12.0 load with it off**, so they sound exactly
    as before. FEEL shares MOD HAND's place; **HAND** (which deck the wheels move) moved to the ROUTING page.
- **NU SCHOOL**, a new bank after the expansions: twelve presets, each THE DECK set up for one style. Chirp Stabs,
  Transformer Riff, Dragged Wail, Flare Cutter, Crab Burst, Scribble Buzz, Tear Drag, Radio Scratch, Feedback Rider,
  Spinback Ender, Needle Drop Hits, Live Synth Cuts. Each one's notes say which keys to play. They're on THE NU RECORD
  (Live Synth Cuts on THE LIVE RECORD, with a distorted synth stab to scratch).
- What's ours to guess: these are our own settings from how the styles are generally described, measured but not
  heard here. Tell me which way to push any of them.

## 0.11.0

**THE NU RECORD and SAMPLE: distorted sounds to scratch, built in and made by you.**

Nu-metal's DJs cut up distorted, gritty sounds over the band. Two ways to get them now:

- **THE NU RECORD**, a second built-in record, our own (synthesized by PR7-T, no one's recording), designed from
  the sounds you described in your reference track: a scratched vocal, a distorted guitar stab, and noise and a
  squeal. Four sounds, two seconds apart, one at each cue (DROP 1-4):
  - **a shouted "AAH!"**, driven hard through a megaphone's narrow band, with a growl under it;
  - **a drop-D power chord** (D, A, D) through a high-gain amp and speaker cabinet, choked short;
  - **a feedback squeal** that swells and rises, then **a laser zap** diving down;
  - **palm-muted chugs** at 120 BPM ending on an open chord, good for TRANSFORM.
  The rack's **BUILT IN** key (was HOUSE) steps through the built-in records: THE HOUSE RECORD, THE NU RECORD.
- **SAMPLE**, a new key under the rack's screen: it records what PR7-T is playing (the synth, the DRIVE and every
  other effect, the decks too) onto the deck the rack shows, as its record, to scratch. Press it, then play: the take
  starts at your first sound, so the record starts right on it. Press SAMPLE again to stop (30 seconds at most). The
  key blinks while it waits and stays lit while it records; the screen shows the seconds. The take is trimmed and
  brought to the built-in records' level, saved as a WAV in a **Records** folder beside your presets (on Windows:
  `%APPDATA%\Paragon\Paragon PR7-T\Records`), and your project and presets keep it like any record you load.
  Make a distorted stab with the synth and an insert bus's DRIVE, sample it, scratch it.
- What's ours to guess: how close these sounds are to the ones you like (I can't play audio here). Tell me what to
  push further: more or less distortion, a different word than "AAH", another chord, a harsher squeal.
## 0.10.0

**Two finishes, OBSIDIAN and AURORA**, as on the rest of the PR7 family (PR7-G 0.60.0, PR7-B 0.24.3).

- **OBSIDIAN** is the pearl black unit (Pearl Black renamed), and the default.
- **AURORA** is the pearl white unit (Pearl White + Neon renamed).
- On both, the keys and knobs are black in neon pink-to-orange rings, and the wheels' ribs carry the same neon.
- **Pearl White, with chrome rings, is gone.** If you were on it, PR7-T now opens in Obsidian. If you never picked a
  finish, or were on Pearl Black, it's Obsidian too, which looks exactly as Pearl Black did. If you were on
  White + Neon, it's now called Aurora and stays your finish.
- **Aurora is 10% softer than full white.** Full pearl white was almost dazzling to look at for long, so the whole
  pearl unit (its rim, face, shine and highlights) is drawn at 90% of its old brightness: pure white becomes 230 out
  of 255. It still reads clearly as a white unit, not grey. The lettering, neon rings, keys, knobs and screens keep
  their own colours, so they stand out a touch more. Obsidian is unchanged, pixel for pixel.
- SETTINGS > FINISH has just the two buttons, OBSIDIAN and AURORA.
- THE DECK's rack stays pearl black (Obsidian) whatever the finish, as before.

Only the look changed; nothing about the sound, the presets or your projects.

## 0.9.1

**The mixer between the decks in the turntables' Tron look.**

0.9.0's mixer between the two turntables was in the plain style of the rest of the window. Now it matches the
turntables, drawn from the same recipe their 3D renders use (gloss black, a neon edge running pink to red to
orange from left to right, glowing on a black floor with a faint red grid):

- **The floor runs on under the mixer:** the red grid continues between the turntables, lined up with the grid in
  their pictures, so the two decks and the mixer stand on one table. (DECK B moves in a few pixels at most so its
  grid lines up too.)
- **The mixer:** a gloss black body with a neon edge, pink at the left to orange at the right, glowing on the floor.
- **The record strips:** black screens with thin neon edges; the sound drawn in the neon's colours (dim where the
  needle has played), the needle a glowing line with a white-hot middle.
- **The keys:** gloss black with neon edges, each in its place's colour; they light up while held.
- **The crossfader:** its slot a neon tube, each side as bright as the deck at that end is heard (so you see a cut);
  the cap black with a white-hot line; DECK A and DECK B in their ends' colours.
- With the rack hidden, the mixer's parts stay together, centred between the turntables.

Only the look changed; nothing about the sound.

## 0.9.0

**THE SECOND DECK: two turntables and a real A/B crossfader.**

A DJ's table has two decks with the mixer between them, so PR7-T has too. **DECK B** is a whole second turntable,
the same as the first: its own record, keys, motor, pitch fader, cues, scratch library, mixer channel (CART, EQ,
KILLs, FILTER, WEAR) and its own sends and insert bus. Off by default, so your projects sound as they did.

- **The page:** DECK A on the left, DECK B on the right, the mixer between them: both records' strips, the keys
  (for the deck you're showing), and the crossfader. Grab either record with the mouse to scratch it.
- **The rack shows one deck at a time:** the new **A** and **B** keys under its screen choose which (grabbing a
  turntable shows its deck too). LOAD and HOUSE put a record on the deck shown. The FADER page is the mixer's, shared.
- **The crossfader is now A/B**, as on a DJ mixer: towards A cuts B, towards B cuts A, and in the middle both are
  heard (with CURVE at CUT, both fully: a beat on one deck under scratches on the other). It starts in the middle.
  **HAMSTER** turns it round.
- **CUT and TRANSFORM cut only their own deck's side**, and so do a scratch technique's cuts. CUT now snaps that
  deck to the other edge (open to cut, cut to open), so it works with the fader anywhere, the middle included.
- **HAND** (SCRATCH page): which deck the pitch wheel and MOD HAND move. If that deck's off and the other's on,
  the other.
- **Keys:** DECK B's 12 keys start at **C3** and its scratch keys at **C4** (deck A's stay at C1 and C2), so both
  decks play from one keyboard. Change them on each deck's CUES and SCRATCH pages.
- **Both records are saved** with your projects and presets.
- **Your old projects and presets:** the fader used to mean "1 = the deck open, 0 = cut". When one from before
  0.9.0 loads, its fader is turned round to the same place on the new fader, so deck A sounds exactly as it did
  (tested). **One thing that does change:** if you MIDI-learned a hardware fader to FADER, it now works the other
  way round (A is at the left, as on a real mixer). Turn on HAMSTER, or flip it on your controller, if you'd rather
  keep the old direction.
- Tests check what you'd hear: B's keys play B and A's play A; both together are twice as loud (the same record,
  in phase); each end of the fader cuts the other deck; B's CUT cuts only B; the pitch wheel moves HAND's deck; B's
  record comes back with the project and in presets; an older project's deck A sounds as before.

## 0.8.0

**The scratch library tuned to how DJs really scratch.**

0.5.0's twelve techniques were our own shapes, from general descriptions. This version checks them against
measurements of real DJs: Kjetil Falkenberg Hansen's research at KTH (Stockholm), which tracked DJs' record and
crossfader movements with sensors ("The basics of scratching", 2002; "Analysis of a genuine scratch performance",
2003; with Fabiani and Bresin, 2009), and against how turntablists describe each technique. Where ours differed,
they're changed:

- **CHIRP was wrong; it's fixed.** Hansen: "on every movement forward, the fader closes fast after the start, and
  backwards only the last bit of the sound is cut in." So a chirp is heard at the *start of the push* and the *end of
  the pull*, with the fader shut round the far turn. 0.5.0 cut the end of both strokes instead.
- **TRANSFORMER and CRAB: the fader rests closed now.** In both, a DJ's fader sits shut and is tapped open (a
  crab's thumb springs it back shut after each finger's tap), so you hear short bursts. 0.5.0 had the fader open
  half the time, which sounded more like a gated chop.
- **The pull is quicker than the push.** Hansen measured DJs' backward strokes about 11% faster than their forward
  ones, so every stroke now pushes for 53% of its time and pulls back in 47%.
- **SCRIBBLE is slower**: 16 tiny strokes a second at 120 BPM (a tensed forearm's tremor), not 32.
- **REACH starts at 0.15 of a turn** (was 0.25). A baby scratch cycle measured about 260 ms, and DJs' records mostly
  moved slower than normal playing speed. A quarter turn in that time made the scratches squeal higher than real ones.
  Your saved projects keep the REACH they had; turn it up for the old, wilder sound.
- BABY, FORWARD, BACKWARD, STAB, DRAG, TEAR, FLARE and 2-CLICK FLARE already matched the descriptions; they only
  get the quicker pull.

What's still our guess: the exact shape of a hand's push (we use a smooth ease in and out), where a flare's click
falls, and how long each click lasts. If you have songs or videos with scratches you want PR7-T to nail, send them
(with timestamps) and they can be matched more closely.

## 0.7.0

**THE DECK into the FX: its own sends and insert bus, and the record saved in your presets.**

Until now the deck went straight into the main mix (through the rack's effects, OUTPUT and the LIMITER) but couldn't
reach the delay, the reverb or the insert buses, and a preset didn't know which record was on. A sixth rack page,
**ROUTING**, fixes the first; presets now fix the second. The PAGE keys under the badge are two rows of three now, so
six fit.

- **TO DELAY** and **TO REVERB**: the deck's own send to the FX page's DELAY and REVERB, as a mixer channel's aux
  sends. They take the deck **after its crossfader**, so a cut silences the dry deck but the echoes and the tail ring
  on (tested: after a cut, the delay's repeats are still heard). A send is heard only while its effect is on (FX >
  SENDS); the ROUTING page's screen says so when one is off.
- **INSERT**: NONE, or bus **A-D**: the deck plays into that insert bus instead of the main mix, so its effects
  (DRIVE, GLITCH, MOD, LO-FI) are on the deck, as they are on any oscillator sent there (tested: bus A's DRIVE adds its
  harmonics to the house record's 1 kHz tone, at a steady level).
- All three start at off, so your projects sound exactly as before (tested: sample for sample).
- **The record in your presets**: saving a preset now saves which record is on the deck (the file's place, or the
  house record), and loading it puts that record back. Changing the record (LOAD, HOUSE) marks the preset as changed
  (the `*`), and can be undone. Presets from before 0.7.0, and the factory presets, leave the record alone, so
  browsing them won't swap your record out. As with projects, the sample itself isn't copied into the preset: it's
  found where it was. If it has moved, the deck says it's missing and plays the house record meanwhile.

## 0.6.0

**THE SOUND: the cartridge, a DJ mixer's channel, and a worn record.**

What's between the needle and your speakers on a DJ's setup, on a fifth rack page, **MIXER**. All of it starts neutral,
so your projects sound exactly as they did until you turn something.

- **CART**, the cartridge's voicing: **CLEAN** (flat), **SCRATCH** (the presence lift and softer top scratch
  cartridges are known for: +3 dB around 3.2 kHz, the very top a little softer) and **WARM** (rounder highs, a little
  more low end). Our own voicings, not copies of anyone's cartridge.
- **LOW, MID, HIGH** with **KILL LOW, KILL MID, KILL HIGH**: the mixer channel's EQ as an *isolator*, the kind battle
  mixers have. The sound is split into three bands (under 250 Hz, 250 Hz to 2.5 kHz, over 2.5 kHz) that add back up
  perfectly flat, and each band can be turned up to +6 dB, turned down, or killed outright (measured: a kill takes its
  band down by more than 40 dB, the rest untouched). Killing the bass on a drop, or the highs on a build, is clean.
- **FILTER** and **RES**: the one-knob DJ filter. Left of centre a low-pass sweeping down to a muffled 60 Hz, right a
  high-pass up to a thin 8 kHz, the centre off. **RES** gives it the peak DJ filters sing with. Swept straight across
  the centre it fades over instead of clicking.
- **WEAR**, a worn record: surface hiss and crackle that are *in the groove*, so they move with the record: louder
  and brighter as you scratch it faster, silent when you hold it still. And a warp: the pitch wobbling a little (up
  to 0.4% either way) once each turn.
- Every switch and change is smoothed (a kill is a 5 ms fade, a section switching in or out a 10 ms crossfade), so
  nothing clicks.
- **Fixed: HAMSTER's key didn't work.** On the rack it showed off and pressing it didn't change HAMSTER (0.4.0 and
  0.5.0); the knob-free switches on the rack (HAMSTER, the KILLs) now light while they're on and switch when pressed.

## 0.5.0

**THE SCRATCH LIBRARY: a scratch on every key, in time with your song.**

- **Twelve techniques, one per key**, on a block of their own (**SCRATCH KEYS**: C2 by default, the octave above the
  deck's own keys; OFF gives the keys back to the synth): **BABY** (C), **FORWARD** (C#), **BACKWARD** (D), **CHIRP**
  (D#), **STAB** (E), **DRAG** (F), **TEAR** (F#), **SCRIBBLE** (G), **TRANSFORMER** (G#), **FLARE** (A),
  **2-CLICK FLARE** (A#), **CRAB** (B).
- Each is a hand on the record and the crossfader together: the record pushed and pulled (BABY forward and back;
  TEAR back in two moves with a stop; SCRIBBLE tiny tense strokes; DRAG a slow push) while the fader cuts it (FORWARD
  heard on the push, BACKWARD on the pull, CHIRP each stroke's tail cut, FLARE one click shut in each stroke, the
  2-CLICK FLARE two, CRAB four quick taps, TRANSFORMER chopping 1/32s). Our own shapes, from how these scratches are
  generally described; tell me if one should feel different.
- **In time with your song**: each takes a set number of beats at the song's tempo (BABY, FORWARD, BACKWARD, CHIRP,
  STAB and SCRIBBLE half a beat; DRAG, TEAR, the FLAREs and CRAB a beat; TRANSFORMER two). **RATE** plays them at half,
  normal or double speed.
- **How hard you hit the key** sets the stroke: soft a short one, hard the full **REACH** (40% to 100% of it).
- **Hold the key and it repeats**; let go and it finishes the stroke it's on, then the motor takes the record on (or,
  with the motor stopped, it stays where the scratch left it: back where it started).
- Its cuts go through the crossfader as yours do (CURVE, and the 1 ms ramp that never clicks).
- **MOD HAND** (off by default, since the synth uses the mod wheel): the mod wheel as a hand on the record. Unlike the
  pitch wheel it stays where you leave it; the whole wheel moves the record twice REACH. Still for a moment, the hand
  lets go, and takes the record again from there when you move it.
- **A SCRATCH page on the rack** (the fourth PAGE key): REACH, RATE, MOD HAND, SCRATCH KEYS, and a screen of the
  techniques with their keys, the one playing lit. **Click a technique to play it** (held, it repeats). The record's
  screen names the technique while it plays.
- **Fixed: stuck keys.** A held key (HOLD, CUT, TRANSFORM, a technique) used to stick if you moved its keys (KEYS,
  SCRATCH KEYS) or turned the deck off while holding it, as its note-off then went to the synth (a scratch would
  repeat for ever). The deck now lets go of them.

## 0.4.0

**THE CROSSFADER, and THE DECK's controls on a rack unit like PR7-I's.**

- **The crossfader** (stage 3): half of every scratch. The deck's channel is cut in and out the way a DJ mixer's is.
  - **FADER**: how open it is. Open by default, so your 0.2.0 and 0.3.0 projects sound exactly as they did.
  - **CURVE**: from **SMOOTH**, a mixing fade (-3 dB at the middle), to **CUT**, a scratch mixer's cut: fully open
    after the first 1% of the fader's travel. It starts on CUT.
  - **HAMSTER**: turns the fader round, as many scratch DJs set theirs.
  - **Two new keys**: **CUT** (F#) flips the fader while you hold it: it cuts the sound, or with the fader closed it
    taps it open (with the pitch wheel: chirps and stabs). **TRANSFORM** (G#) chops the sound on and off in time with
    your song while you hold it, at **TRANSFORM**'s rate (1/8, 1/16, 1/32, 1/8T, 1/16T): the transformer scratch. With
    the song stopped it keeps its own time, from when you pressed it.
  - Every move is a 1 ms ramp: as sharp as a real cut sounds, without a click.
  - **A crossfader on the page**, under the record, to drag with the mouse, its open travel lit as the deck is heard.
    Or right-click FADER on the rack to MIDI-learn a controller's fader.
- **The rack**: all of THE DECK's controls are now on one of the family's rack units across the top of the page, the
  same as PR7-I's guitar rack and PR7-O's: the pearl black unit with its red light, PARAGON PR7-T, the big knobs with
  their values on small orange screens, the small neon keys, the LED screens. Three pages, from the PAGE keys:
  - **DECK**: PITCH, RPM, START, BRAKE, SPIN, SPIN TIME, REACH, NEEDLE.
  - **FADER**: FADER, CURVE, TRANSFORM, HAMSTER, and a screen of the crossfader at work.
  - **CUES**: CUE 1-4, KEYS, and a screen listing the deck's keys.
  - The screen shows the record, whether it's playing, stopped or going backwards, and where the needle is; under it
    **ON**, **LOAD** and **HOUSE**. **DECK OUT** has the deck's own meter (after the crossfader: you see the cuts) and
    its **LEVEL**. The rack is pearl black whatever finish you choose, as PR7-I's is.
- **HIDE RACK / SHOW RACK**, as on PR7-I: hide the rack once your settings are made and the turntable gets the page's
  height.
- The keys under the record now include CUT and TRANSFORM (in two rows when the rack's hidden, so their names fit).

## 0.3.0

**THE TURNTABLE in the family's "Tron" look.**

- **The DECK page's turntable is now our own 3D deck, in the same "Tron" look as PR7-D's kit, PR7-I's guitar and
  PR7-O's strings**: a gloss black plinth with a glowing edge, a black chrome platter with a neon rim and strobe dots,
  black vinyl with a glowing label ring and "PR7-T" on the label, a tonearm with a neon strip, the pitch fader,
  START / STOP and 33 / 45, on a gloss floor with the red grid. The neon runs pink at the left through red to orange
  at the right, as the kit's does. Modelled and rendered in Blender with the same materials, lights and glow as the
  guitar's. Our own design: no maker's layout, name or logo.
- **It moves**: the platter turns as the record does (forwards, backwards, held, spun back), the arm swings in as the
  needle plays through the record, and the neon brightens as the record turns (dimming as it stops).
- **Grab the record** as before: drag round it with the mouse to scratch. Now only the record grabs it (not the
  plinth around it).
- The turntable takes about half the page at its own shape; the knobs beside it are a little narrower.
- Light on the CPU: the pictures are shrunk to your screen's size once (not on every frame, the lesson of PR7-D's kit
  view), and the deck is only redrawn when something on it moves: a stopped record costs nothing.

## 0.2.0

**THE DECK: a turntable to scratch, hold, spin back and drop the needle on.**

- **A new DECK tab**, beside SYNTH: a record on a platter, played at whatever speed and direction the motor and your
  hand give it, forwards or backwards, as nu-metal's DJs played theirs. Our own design.
- **Off by default**, so every preset and project plays as before. Turn it **ON** and the deck takes 12 keys (from C1,
  the on-screen keyboard's lowest octave; **KEYS** moves them) and the pitch wheel away from the synth:
  - **PLAY** (C), **STOP** (C#), **BACKSPIN** (D), **HOLD** (D#, while held), **DROP 1-4** (E, F, G, A).
  - **The pitch wheel is your hand on the record**: push it and the record moves forwards, pull it and it goes back,
    as far as **REACH**; let it spring back and the record comes back with it (a baby scratch). Left at its centre a
    moment, the hand lets go and the motor takes the record on again.
  - Or grab the **platter** on the page with the mouse and drag round it.
- **The motor**: **START** (how long it takes to come up to speed) and **BRAKE** (how long to stop; a long BRAKE is a
  tape-stop wind-down), the **PITCH** fader (+-16%) and **33 / 45 RPM**. A slipmat under the record: let go of it and
  it catches up with the turning platter in about 20 ms.
- **BACKSPIN**: the record thrown back at **SPIN** times its speed, slowing to a stop over **SPIN TIME**.
- **HOLD**: a hand holding the record still; let go and it's straight back up to speed. With DROP: stabs.
- **Needle drops** at **CUE 1-4** (anywhere on the record), with the needle's thump and crackle (**NEEDLE**; louder for
  a harder key). The jump fades the old place out under the new in 4 ms, so it never clicks.
- **It sounds like a turntable**:
  - The record's loudness follows its speed, as a real cartridge's does: a slow drag is quiet, a fast scratch loud
    (up to +6 dB), a record held still silent. At normal speed it's exactly the sample's level.
  - It's clean at any speed: a sped-up sample's highs would fold back down as harsh, grainy noise (aliasing). The
    deck keeps the record filtered to a half, a quarter and an eighth of its band and reads it through a high-quality
    interpolator whose cutoff follows the speed. Measured: a 15 kHz tone read twice as fast is more than 60 dB down;
    tones that fit pass at full level.
- **Records**: **LOAD RECORD...** puts on a sample of yours (WAV, AIFF, FLAC or Ogg, up to 3 minutes), remembered
  with the project (if the file goes missing the page says so and plays the house record meanwhile). **THE HOUSE
  RECORD** is ours, built in: an "ahh", a horn stab, a short drum break and a 1 kHz tone, two seconds apart, one at
  each cue's starting place. All synthesized by PR7-T: no one's recording.
- **The page**: the platter (turning as the record does, the arm moving in as it plays through), the record as a
  strip with the needle and the cues, the keys as buttons, the speed (and BACKWARDS), and the knobs.
- The deck goes through everything after the synth: the rack (FX), OUTPUT and the LIMITER.
- Not yet: the crossfader (stage 3), the scratch library (stage 4), a bigger platter view (stage 5), the DJ mixer's
  sound (stage 6). The deck doesn't feed the sends or the insert buses yet, and presets don't store the record (the
  project does).

## 0.1.0

**Paragon PR7-T: the turntable instrument of the PR7 family, starting from PR7-K 0.74.1.**

- Its own plugin: "Paragon PR7-T" (plugin code Pr7t, VST3 category Instrument Sampler), so it installs beside PR7-K
  and its other siblings. Its own presets folder (`Paragon PR7-T`) and settings file: nothing is shared with PR7-K's.
- A "-T" logo built from the P's parts, in the family's slanted, speed-cut lettering.
- Everything else is PR7-K 0.74.1's: the synthesizer, the effects rack, the presets, MIMIC, the arpeggiators.
