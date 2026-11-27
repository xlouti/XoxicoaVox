# Xoxicoa Vox v1.0 - feature list

A Mac effect plugin (VST3 + AU) that makes any sound **talk and sing**. It pushes your lead, pluck, keys, pad or
808 through the shapes of a mouth saying A, E, I, O and U, so you get vocal chops, choir "aahs" and talkbox-style
melodies without any vocals. Put it on a melody or lead channel.

## The vowel display (top left)
- Shows live what the "mouth" is doing: the glowing curve is the vowel shape, the dots are the formant peaks
  (F1, F2, F3) that make a vowel sound like a vowel, and the thin pink / peach lines are the other choir singers.
- A big letter shows the vowel you hear right now and pulses with every chop. The A - E - I - O - U strip at the
  bottom slides as the vowel moves.
- **Drag on the display**: left / right = Vowel, up / down = Size (mouth size). Double-click = back to A, normal size.

## Vowel
- **Vowel**: A, E, I, O, U and every blend in between (for example "A>E 40%"). When VOWEL SEQ is on it becomes
  **VOWEL SHIFT** and moves the whole pattern through the vowels.
- **Size**: the size of the mouth / throat. Left = giant, deep man's voice; right = small, chipmunk voice.
  The pitch of your notes doesn't change; only the vowel colour does.
- **Resonance**: low = soft, smooth vowels; high = sharp, singing, almost whistling vowels.

## Throat + Mix
- **Buzz**: throat buzz. It adds harmonics, so even smooth sounds (bells, sine 808s, soft keys) have something for
  the mouth to shape and can "say" the vowel.
- **Breath**: whispered air shaped by the same vowel. It follows your sound's level, so it never hisses on its own.
  Turn it up high for ghost whispers.
- **Mix**: dry / wet.

## Choir
- **Voices**: Solo, or a choir of up to **6 singers**. Each singer has its own mouth size (low to high voices),
  slightly different timing, and its own place in the stereo field.
- **Drift**: how loosely the singers follow each other (pitch wander, mouth wander, timing spread). Low = tight
  stack, high = a real loose choir. On Solo it adds a slow human wander.
- **Vibrato**: singer vibrato, about 5 Hz, up to about 30 cents. Each singer's vibrato runs at its own speed.
- **Width**: stereo spread of the singers. On Solo it gives the left and right a slightly different mouth.
- **Output**: -24 to +12 dB.

## Vowel sequencer (bottom)
- **VOWEL SEQ**: when it's on, the mouth follows the pattern in time with FL.
- **The grid**: 16 steps x 5 vowels. Click a cell to pick that step's vowel. Click the lit cell again (or
  right-click) to make the step a **rest** (hollow box). Drag across the grid to paint. Steps past STEPS are dimmed,
  and the playhead follows FL's song position.
- **Rate**: 1/2, 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32.
- **Steps**: pattern length, 1 to 16 (odd lengths give rolling patterns over the bar).
- **Glide**: 0 = the mouth snaps from vowel to vowel; high = talkbox slides ("wah-yah-ooh").
- **<< / >>**: shift the pattern a step left or right.

## Syllables (they use the step grid)
- **Chop**: vocal-chop gate. Rests go silent and every played step becomes its own syllable. 0 = no chopping.
- **Syllable**: chop length, from short "ta" stabs to long "aah" notes.
- **Consonant**: at the start of every played step, the mouth opens from closed ("ya / wa") with a small "t" click.
  This is what makes chops sound like syllables instead of a volume gate.
- The chop and consonant work even with VOWEL SEQ off (the vowel stays fixed and only the rhythm plays).

## GENERATE
- Pick a style and hit GENERATE. It rolls a new setting **and** a new vowel pattern, like the Synth's Type + GENERATE.
  - **Rage Chops**: 1/16 or 1/8 chopped syllables, consonants, buzz, tight 1-3 singer stacks.
  - **Pluggnb Choir**: 3-6 singer "aah / ooh" choir, wide, with vibrato, sometimes slow vowel changes.
  - **Angel Pad**: big small-mouthed choir (bright "ee / ih"), breath and wide spread.
  - **Talkbox**: solo, buzzy, gliding A-E-I-O-U melodies on 1/4 or 1/8.
  - **Whisper**: breathy ghost voices, sometimes slowly changing vowels.
  - **Glitch**: fast 1/32 and triplet syllables, odd lengths, sharp vowels.
- **WILD** slider: 0 = safe, close to the style; 1 = far out (odd pattern lengths, more rests, random vowels,
  extreme sizes). Measured: wild 1 spreads the knobs about 2x wider and gives about 3x more rests than wild 0.
- Results are named like "Gen: Rage Chops 417" (no '#').

## 18 factory presets
Init (Aah), Rage Vox Chops 1/16, Rage Ya-Ya Lead, Pluggnb Choir Aah, Pluggnb Ooh Pad, Angel Stack,
Talk Lead A-E-I-O, Whisper Ghost, Giant Monk Choir, Chipmunk Chops, Wah Wah 1/8, Triplet Vox 1/8T,
Robot Vowels 1/32, Breath Pad, 808 Sing, Stutter Syllables, Soft Hum (Mmm), Pluggnb Yeah Chops.

## How Vox is different from what you already have
- **Synth Vox Formant / Air Vowel**: those are 3-band vowel filters *inside the synths* (only on their own
  oscillators). Vox works on **any audio** (a sample, a Serum lead, a loop, an 808) with a 5-formant vocal tract,
  and adds the vowel sequencer, syllable chops, consonants, choir, breath and buzz.
- **Sampler / FX Ghost Voice "Formant"**: that is a tone colour on a pitch-shifted double. Vox has no pitch shifter.
- **Shaper Volume lane / FX Rage Stutter**: those gate or repeat audio. Vox's Chop is part of a syllable: each step
  gets its own vowel and a consonant onset, so it sounds like a vocal chop, not a volume gate.
- **Cube faces** (Key Resonator, Freq Shifter, Spectral Freeze, Grain Scatter, Ring Mod, Reverse Echo): none are
  vowel filters. Vox has no granular or spectral (FFT) processing, no reverb, delay, distortion stage or EQ.

## Look and size
- Plum black with **hot pink (FF4F93)**, **peach (FFC2A1)** and **soft lilac (C9A2FF)** accents, cream text.
  Different from Shaper (black / lime), Air (pale sky / lavender), Rage (black / red), Cube (black / violet),
  Glass (teal / cyan) and the new granular plugin (amber / coral).
- The window is **900 x 560**, so it fits your 800 px screen with room for FL's title bar.

## Automation and saving
- 18 FL automation targets: Vowel, Size, Resonance, Buzz, Breath, Choir Voices, Drift, Vibrato, Width, Vowel Seq,
  Step Rate, Steps, Glide, Chop, Syllable, Consonant, Mix, Output. Automating Vowel gives hand-drawn "talking".
- The step pattern, GENERATE style, Wild and the preset name all save with the project.

## Light on your 2015 MacBook Air
- **Zero latency** (reported to FL as 0). It's all filters and very short delays, so it's safe on any channel.
  The choir singers are spread up to about 30 ms behind each other on purpose (that's the choir effect), but the dry
  signal is not delayed.
- Audio CPU on the build box: about 0.75 % of one core solo and 2.7 % with a 6-singer choir. On a 2015 i5,
  expect about 3-10 %.
- Screen: the vowel display takes about 1 ms per frame (about 3 % of a core at 30 fps while it moves) and nothing
  when it's still. It doesn't use OpenGL.

## Honest limits
- Vowels need harmonics to shape. Buzzy sounds (saws, squares, supersaws, plucks) talk the clearest. Pure sines and
  soft bells need some **Buzz**.
- It's a vowel effect, not a real voice. It won't say words. The consonant is a "ya / wa / t" onset, not real speech.
- Vox keeps the wet sound at about the same loudness as your input, and a built-in limiter keeps it under about
  -2 dBFS. Very sharp settings (high Resonance with fast chops) can sound a little quieter than the dry sound.
- The sequencer follows FL while it plays. When FL is stopped, it runs on its own clock (at the last tempo, or 150 BPM).
- Not tested in FL Studio on a Mac yet. CI will check the Catalina build and run auval.
