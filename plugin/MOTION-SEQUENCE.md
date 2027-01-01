# Motion sequence

Open **PARTS → SEQUENCE**, select an audible part and check **Enable Lane**.
Start with **Cutoff**, **4 beats**, **Loop with host** and **Sine**. Hold
a note and turn **Depth** down to 50%. The bright curve shows the movement
you hear. The faint outline shows the full range.

Each part has one lane. Choose cutoff, filter profile or resonance as its
destination. A cycle can last 1, 2, 4, 8, 16 or 32 beats. **Restart on note**
starts the part's cycle again on a new note. The lane uses host tempo
when available and falls back to that part's LFO 1 tempo.

## Choosing a curve

- **Drawn** joins eight editable points and loops back to the first.
- **Triangle** rises from the bottom and falls at a constant speed.
- **Sine** starts in the middle and slows down at each extreme.
- **Sawtooth Up** rises and drops back at the loop boundary.
  **Sawtooth Down** falls and jumps back up.
- **Square** spends half the cycle high and half low.

**Invert** flips the curve vertically. **Reverse** plays it backwards.
These give different results on an asymmetric drawing. Reversing a
triangle leaves it unchanged. **Smooth** rounds saw and square transitions
over 1/64 of the cycle. It stays inactive on the other shapes.

**Depth** scales the movement from 0% to 100%. Double-click for full
depth. Turn off **Enable Lane** to hear the part without its sequence.

## Keeping a drawing

Switch between shapes freely. Choosing **Drawn** brings back the stored
points. **Editing the graph replaces those points.** The first edit
samples the current curve at eight positions, applies any inversion or
reversal to the points and switches to Drawn. Depth stays separate.
An eight-point drawing can only approximate a sine or a sharp edge.
**Flatten** clears the points and resets the shape controls. It keeps
the destination, length, trigger and enable setting.

## Try two layers

On a two-layer patch, set both lanes to Cutoff, 4 beats and Loop with host.
Give P1 a rising saw and P2 a falling saw. Start at 30% depth and listen
to the layers exchange brightness. Enable Smooth on both and compare
the turn of the loop. The lanes run independently of [Link](LINKED-KNOBS.md).

Patches and projects retain the shape settings and the eight points for
each part. The lane settings are outside the host automation list.
