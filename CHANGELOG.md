# What's new

## 1.3.2, 16 December 2026

Install it with the 1.3 patcher: it fetches 1.3.2 by itself when you patch with internet. Use the same official `XDJ1KMK2.UPD`.

### Fixes and changes

- The browse list INFO column shows the track's colour as a small square before the title, as on the deck INFO page, in folded and unfolded lists
- Tracks you've added to the TAG LIST show their title in amber in the lists (deep purple in the LIGHT theme), so you can see what you've tagged. A loaded track's title stays green

## 1.3.1, 16 December 2026

Install it with the 1.3 patcher: it fetches 1.3.1 by itself when you patch with internet. Use the same official `XDJ1KMK2.UPD`.

### New

- NEXT CUE in UTILITY switches the NEXT CUE box from bar counts to your memory cue names: the one just passed, the next and the one after. Long names scroll after a short pause. Tracks with no named memory cues keep the bar counts. The choice is kept when the player is off

### Fixes and changes

- Memory cues show their rekordbox colours, as on the stock player, on the overview, the waveform and the quick view bar. Before, they were all red
- With WAVEFORM COLOR set to 3-BAND, the track position strips use the 3-band colours too
- The PLAYER number box is grey and blinks until the player is linked, and has an outline, as on the stock player

## 1.3, 15 December 2026

Install it as usual with patcher 1.3 and the same official `XDJ1KMK2.UPD`, without going back to stock first.

### Light theme

- THEME in UTILITY: DARK, or LIGHT for a light screen everywhere: a soft grey page, blue lit keys, crisp text and bolder beat marks. Coloured keys, waveforms and album covers keep their colours. The choice is kept when the player is off

### Look

- BACKGROUND COLOR in MY SETTINGS colours the deck's title strip and the list headers, in the stock player's shades
- Over LINK, another player's lists show that player's colour, stock players included
- A slimmer title strip, larger list names, framed list columns, and EMPTY for an empty category
- Soft rounded corners on the quick pads, pop-ups, list headers and SHORTCUT buttons
- LOOKING FOR PLAYERS..., LOADING... and NO USB sit in the middle of the page
- The rekordbox button shows the rekordbox logo

### PERFORM and hot cues

- PERFORM LAYOUT in UTILITY: COMPACT, or LARGE for bigger keys: BEAT JUMP on the bottom row, and a top row that switches between hot cues and loops
- GATE CUE in UTILITY: ON, or OFF so a hot cue pressed while paused plays on, as on the stock player. A GATE CUE pill on the screen switches it with a tap; on the lists SLIP moves above SYNC and MASTER
- Hot cues that hold a loop have orange pads, as on the stock player
- Quick pads: tap NEXT CUE to open hot cues, tap again for BEAT JUMP, then BEAT LOOP, then close. Also on BROWSE, INFO and TAG LIST. They follow PERFORM LAYOUT, show the track's waveform above them, and come back after PERFORM or when you unfold a list
- PERFORM: cleaner header, with the title, bar count and other player's line lined up

### Deck screen

- Smoother, steadier waveforms on every page, without pulsing or jitter
- Thin beat and bar marks, as on the CDJ-3000X, on a taller waveform, with hot cue flags above them
- The track position strip is taller, no longer dims the played part, and shows hot cues as rounded tags
- An orange triangle marks where a loop starts, under the track position strip and in the lists, as on the CDJ-3000X
- An eye beside the other player's label hides or shows your track's title
- The other player's label, such as P1, shows in that player's colour
- The other player's band is taller, and in SYNC its marks line up with yours
- On the master player the band shows MASTER PLAYER, as on the stock player. PHASE METER ON MASTER in UTILITY: SHOW to see the other player there too
- The band, phase meters and ms read-out follow the other player smoothly through pauses, loops, jumps, CUE and scratching
- TYPE 2 rulers work as on the stock player and move smoothly, also while you turn the platter
- KEY on the SHORTCUT page: AUTO, Am or 8A (Camelot)
- WAVE INFO on the SHORTCUT page hides the bar and beat count on the waveform. TAP TEMPO BOX moves to PLAYBACK
- NO BEAT GRID in the band when the other player's track has no rekordbox analysis

### Lists

- Full-screen browsing: swipe down on any list for 12 rows; swipe up to bring the deck back. Works on USB, LINK, FOLDER, playlists, TAG LIST, SEARCH, UTILITY and during a letter search, and from the INFO column too
- The line at the bottom of full-screen lists, SEARCH and TRACK FILTER shows the loaded track's waveform and a MASTER key
- Lists open as fast as on the stock player and stay complete on quick turns, also over LINK
- The selected row is blue, and long titles scroll, as on the stock player
- BROWSE > KEY: the master player's key folder is green
- TRACK FILTER: MATCH MASTER takes the master player's BPM and key as you hear them and follows its next track. TRACK FILTER TAP in UTILITY lists those tracks with one press of TRACK FILTER
- Holding TRACK FILTER on the deck screen opens the filter page, as on the stock player
- Stripes run to the bottom of every list and pop-up
- LOAD PREVIOUS TRACK has a track count and closes once a track loads
- NO NAME for a USB drive without a name
- NO REKORDBOX ON LINK when no computer answers

### TRACK INFORMATION page

- The file format under the cover, such as "WAV 24-bit 48 kHz"
- The track's colour as a dot, and its comment in its own row
- Long titles shrink to fit
- INFO opens quickly, and at once for the same track
- The deck's INFO page folds like the lists: five rows and the whole comment
- The INFO column shows the loaded track and LOADED ON PLAYER n, also over LINK

### Files

- WAV files with an extensible header play, where the stock player refuses them with E-8305. They must still be 16 or 24-bit, 44.1 or 48 kHz

### Error messages

- The ERROR card says why a file is refused (E-8305) or cannot be read (E-8302), and what to do about it
- No more flash of the stock player's sentence before the error

### Language

- COMMENT and "No earlier track to load" follow the player's LANGUAGE setting
- The ERROR card's reasons and a few short labels, such as NO USB and NO BEAT GRID, stay in English

### Patcher

- The apps fetch the newest Plus firmware themselves when you patch, so new builds no longer need a new download
- The Mac and Windows apps update themselves: they ask before installing a newer version

### Fixes

- A computer on the USB cable (CONTROL MODE, as used by djay or rekordbox in HID mode) no longer switches the whole screen back to the stock look. The page is in the Plus design, and the TRACK box shows PC
- Sorted playlists fold and unfold like the others
- The rotary knob scrolls lists as on the stock player, and no longer skips SEARCH on BROWSE
- LINK INFO with three players shows each player's own track
- Small text fixes: "1 memory cue", NO USB shown once, the MENU pop-up beside the KEY box
- The CALL keys after a memory loop while paused match the stock player
- Some large FAT32 sticks no longer stop the screen answering after start-up
- NO USB shows at once when no stick is in
- A track without rekordbox analysis no longer shows the previous track's waveform
- The QUANTIZE badge shows the set value when greyed out
- The phase meter type and MS READOUT are kept when the player is off
- PERFORM: no specks on the lit BEAT JUMP keys, and no stray dots by the title
- SEARCH results show all their columns at once, and nothing covers the keyboard
- Long LINK sessions stay responsive

### Screen flashes

- Lists, SEARCH, TAG LIST and TRACK INFORMATION open without an empty page or stray text first
- Loading a track no longer flashes an empty deck panel or the old title
- No more blinking title row, cover, tabs or USB/LINK lamps when moving between pages
- LOOKING FOR PLAYERS... and LOADING... show at once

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
