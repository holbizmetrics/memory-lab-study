# Auditioning a folder

1. **LOAD** one `.mlpatch` or drop one onto the editor. **SAVE** also sets
   the starting file. The arrows beside the name are now available.
2. Play a short phrase, then click **›** to try the next sound. Use **‹**
   to go back. Both arrows wrap at the ends of the folder. The current
   page and edit part stay selected. Hover over a shortened name for the
   full title.
3. Turn a knob, step to a different file, then click the header **UNDO**.
   You get the previous sound, including the knob edit, its display name
   and your position in the folder. You can even recover edits if someone
   has moved the previous file.

**Use Undo for edits.** An arrow always reads the neighbouring patch from
disk. Going back with the other arrow loads the *saved* version. Undo keeps
one snapshot, replaced by the next successful arrow click. It replaces
any changes made since that click. Save a sound you want to keep.

## What changes

An arrow replaces the whole instrument patch, including its parts, routing,
levels and patterns. Start with a comfortable monitor level. Play fresh
notes to hear settings that latch at note-on. Host automation can still
change the controls.

The arrows follow natural filename order, so Sound 2 comes before Sound 10.
Only files ending in `.mlpatch` in this folder are included. Subfolders,
including any FX subfolder, have their own browsing order. If a neighbour
fails to load, the name, sound, folder position and Undo stay intact. Check
the message above the keyboard for the filename. Click the same arrow
again to move past it. The opposite arrow starts from the loaded sound.

## Scope

- The folder is scanned on each click. A folder with just one patch will
  keep your edits and tell you that there are no other patches.
- A successful explicit LOAD, SAVE or drop starts a new browsing session
  and clears the previous switch's Undo. Dropping a file and using the
  arrows leave the file chooser's remembered Save folder alone.
- Browsing is independent of SOUNDS and Dice history. Link does not
  broadcast file loads across parts. Confirm the active Link group before
  tweaking a new sound.
- Closing and reopening the editor keeps the session in the live instance.
  A host project restore clears the file position and Undo. The project
  retains the sound and its title. Load or drop a file to browse again.
