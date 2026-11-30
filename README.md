# Shorelines

A generative ambient instrument for a shore and its rock pools, for the M-VAVE FM-1, by sound artist [Alan Raw](https://alanraw.co.uk/sound-practice/).

**[Play it in your browser](https://misterraw.github.io/shorelines/emu/)** · [Install it on an FM-1](https://misterraw.github.io/shorelines/install/)

Shorelines plays itself: soft pads, bells on tape loops of unequal length and a gliding bass, with a place around
them. On the **Shore**, two curlews call over the waves, and the wind moves gently across. In the **Pools**, water
drips from cave and cliffs into rock pools, each drip a note of the chord, and a stream trickles past. There is no
beat. The place leads the music: a breaking wave can bring in the next chord, the bells answer the curlews, and the
drips find the chord's notes.

It came out of my *Soundmarks of the Wild Margins* project, during action research for my MA in Creative Practice at
Plymouth Marjon University's Make Happen Institute, in which people imagined a natural place thirty years on and
described what they wanted to hear: birdsong and water, gentle waves and weather, and not storms and pounding
machines.

## What it has

- Eight pieces, *Sea Glass* first. Pad colours Rhodes, Voices, Reed and Bowed, with a sub-octave; bell voices FM,
  Bowl and Tine; a tape echo, a tape loop and a plate reverb.
- The Nature page (SEQ): Place (Shore or Pools), and Birds, Sea and Wind, or Drips, Stream and Wind.
- A night-shore screen: the moon crossing towards the next chord, the pad's glow on the horizon, the waves, groyne
  posts for the scale, the bell loops as strandlines of pebbles.
- As a sound artist I enabled this for the studio: ten channels of USB audio (the mix on 1 and 2, dry stems of the
  pad, bells, bass, curlews, and water and wind on 3 to 10), MIDI out (pad 1, bells 2, bass 3, drips 4), MIDI clock
  in, and a Novation Launchkey's knobs (CC 21 to 28, the mod wheel). Keys in: change the scale, or play the bells.

## Build

As AMB-1, on [fm1-base](https://github.com/charlesvestal/fm1-base): see `BUILDING.md`. The files are named
`shorelines.fwsc`; the browser emulator is `./build.sh --web`.

## Credits

Forked from [AMB-1](https://github.com/charlesvestal/fm1-amb) by Charles Vestal (its README is kept as
`README-AMB-1.md`). The curlew's voice follows the bird model in [JIANT FM](https://github.com/juanjiant-bit/JIANT)
by Juan Jiant. Built on fm1-base and felucca-bsp, from [Felucca](https://github.com/hugelton/Felucca) by Leo
Kuroshita (Hügelton Instruments).

Licensing: `LICENSING.md`.
