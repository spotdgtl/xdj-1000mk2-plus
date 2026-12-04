# What's new

## 1.2, 4 December 2026

Install it as usual with patcher 1.2 and the same official `XDJ1KMK2.UPD`. There is no need to go back to stock first.

### USB sticks

- exFAT sticks and drives, as well as FAT32. Hot cues and memory points are saved to them as the stock player saves them to FAT32, and are kept after the stick is taken out. No limit on how many different tracks you load (tested with 5,000 in a row). Keep some free space on the stick: on a nearly full exFAT stick a hot cue save can fail. The stick you update from must still be FAT32

### Deck and PERFORM

- Quick hot cue view: double-tap NEXT CUE to bring up pads A to H, with a slim position bar above them; double-tap it again to put them away. The track position strip works as on the stock player
- The TRACK number is right for tracks loaded from far down a long list, also over LINK
- The other player's remaining time in the title row, red in the last 30 seconds
- With SYNC on, TEMPO shows the tempo you are playing at, and your slider's position in grey beneath it. It used to show a much larger figure
- The tempo range badge in the stock player's colours: ±6 green, ±10 red, ±16 white, WIDE in red letters
- NO TRACK LOADED in the track position strip when the deck is empty
- EMERGENCY LOOP in a red bar under the track position strip
- Error codes (E-xxxx) in an ERROR card in the style of the other screens
- PERFORM: the band at the top on the same black as the waveform
- A tap on the time or the TEMPO box no longer also switches the band at the top of the screen, and a tap on the band switches it exactly one step
- Cleaner light bars and softer corners on the lit buttons

### Lists, info and TRACK FILTER

- ARTIST column in the track lists, beside the title
- COLUMNS panel under MENU in a track list: switch ARTIST, BPM, KEY and TIME on or off; the other columns close up, and the choice is kept when the player is off
- Larger list text, 16 px. Track, album, artist and other names are in regular weight, like the artist column; only the categories (ARTIST, ALBUM, TRACK and the rest) stay bold
- Album covers in the ALBUM list, also in an artist's albums and over LINK: each album shows its first track's cover; one without a cover keeps the disc
- Scrolling redraws only the rows that change, and the screens no longer show an empty list or a stray word for a moment when you change level
- After a jump through a list, the titles appear at once and the BPM, KEY and TIME of the whole page arrive together, rather than row by row. Loading a track never waits for the list
- A USB icon on the USB row under LINK
- The info beside the list waits until you stop on a track, then appears all at once
- TRACK FILTER: the BPM and range buttons match the key buttons; with no track loaded, the line along the bottom stays dark

### SHORTCUT page

- Regrouped into DISPLAY, PLAYBACK and BROWSE, with the same settings as before
- MS READOUT and TAP TEMPO BOX are ON | OFF pairs

### Language

- The texts that Plus adds follow the player's LANGUAGE setting

### Patcher

- A Windows patcher: one `.exe` for 64-bit Windows 10 and 11, with the same steps and start-up picture choice as the Mac app
- A command-line patcher for Linux, built from the `patcher` folder; the Python script also runs on Linux
- A start-up picture that fills the whole screen, 800 × 480, as well as the 600 × 100 logo. The apps pick one from the image's shape; the script takes `--fullscreen`
