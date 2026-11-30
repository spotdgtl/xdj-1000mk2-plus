# What's new

## 1.1 (Build 223), 30 November 2026

Install it as usual with patcher 1.1 and the same official `XDJ1KMK2.UPD`. There is no need to go back to stock first.

### Mac app (coming soon)

- New: XDJ Plus Firmware Patcher, a Mac app that does what the Python script does without Terminal. Drop in your official file and click Patch Firmware File; it makes exactly the same file as the script
- Your own start-up logo: choose an image and see it on a preview of the start-up screen before you patch. Tested in the emulator
- The Python script stays available, and is still the way to make a revert file for 1.0 and 1.0.1

### Going back to stock

- Your original `XDJ1KMK2.UPD` now takes the player back to the stock firmware, with no patcher needed. The update screen shows "MAIN Ver1.46 -> Ver1.45"; that is expected. See [How to go back to the stock firmware](README.md#how-to-go-back-to-the-stock-firmware)
- UTILITY > VERSION No. shows "Ver 1.45+"
- A player on 1.1 installs any update file, older versions included, so only use files you trust

### TRACK FILTER and MY TAG

- New TRACK FILTER page using the whole screen, with large buttons and a slim line along the bottom showing the loaded track
- BPM: − and + steppers, or tap the number to type it on a keypad, the page's only pop-up
- RANGE on the BPM row, from ±0 to ±10 %, with the exact BPM span shown
- All 24 keys on screen, with the keys that mix with the chosen one outlined; rating and colour on the same page; MASTER PLAYER
- One search after you pause instead of one per tap, so the page stays quick with large libraries
- MATCHES shows the count in full, also above 999, and reads SEARCHING while a search is running
- A tap on a star sets the rating once; it no longer jumps to five stars
- New MY TAG page: all four categories side by side with lines between them, and an AND | OR switch for each
- CLEAR button to switch every My Tag off in one tap

### Deck and PERFORM

- Loop sizing with the rotary: hold TAG TRACK/REMOVE, turn to choose 1/4 to 32 beats, push to start or leave the loop; turning while looping resizes it
- Instant vinyl release: in VINYL mode the track is back at speed the moment you let go of the jog or press PLAY. VINYL RELEASE (INSTANT | KNOB) on the SHORTCUT page
- Larger time display, with A.HOT CUE / A.CUE at the left and MT under TEMPO
- Hot cue pads darken while pressed
- USB, LINK and rekordbox show the source in use with their light bar only
- The loop size label appears only with a track loaded
- Under rekordbox control over USB: beat jump pads and hot cues follow rekordbox, and the 32 beat loop pad, which rekordbox does not support, is greyed
- Taps on the band at the top of the deck screen switch its view every time

### Lists, info and search

- Track info beside the list now also shows the star rating, album and genre, and fills in as you scroll
- TRACK INFORMATION page with an icon for each line
- Track numbers up to five digits in lists and on the deck screen
- Opening a track list goes straight to the full-width list, with LOADING... across the screen and no stray # in the header
- TAG LIST says "No tagged tracks" when it is empty, and shows its count as "n TRACKS"
- SEARCH keyboard: each tap types the key your finger landed on; the search runs after a typing pause; a SEARCH key puts the keyboard away to show the results
- Taps that start at the very edge of the screen, or while a button beside it is held, are ignored, as on the stock player

## 1.0.1 (Build 179), 29 November 2026

- The patcher can now make the file that takes a player back to the official v1.45 firmware: run it with `--revert` on your original `XDJ1KMK2.UPD`. Updating with the original file on its own does not work, because the player skips a file of the version it already runs. See [How to go back to the stock firmware](README.md#how-to-go-back-to-the-stock-firmware).
- The firmware the patcher makes is unchanged: XDJ-1000MK2 Plus build 179, the same as 1.0. There is no need to install it again.

## 1.0 (Build 179), 28 November 2026

The first release.

- The second player's waveform in a band above your own, at the same scale and zoom, with its BPM, key and SYNC status
- Beat alignment read-out, showing how far apart the two players are
- Three views for the top of the deck screen, including two phase meters
- Key sync: tap the key to shift your track to a key that works with the second player's track
- Key shift: up to six semitones up or down, by hand
- A wider waveform that scrolls smoothly
- 3-BAND waveform style, alongside BLUE and RGB
- PERFORM page with beat jump, beat loop and all eight hot cues together
- Beat jump from 1 to 32 beats, loop move up to 32 beats, and beat loop from 1/4 beat to 32 beats
- BPM, key and length together in every track list, with the loaded track highlighted
- INFO page showing track details beside the list
- Faster lists, and reversible sorting by tapping the sort name
- TAP TEMPO BOX: tap the tempo range to step through ±6, ±10, ±16 and WIDE
- SHORTCUT page for the settings you change most
- Touch shortcuts for the time display, BPM, key and the band at the top of the deck screen
- New start-up screen
