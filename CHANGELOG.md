# What's new

## 1.3, 8 December 2026

Install it as usual with patcher 1.3 and the same official `XDJ1KMK2.UPD`, without going back to stock first.

### Light theme

- THEME in UTILITY: DARK, as before, or LIGHT, which turns every screen light. Coloured keys, markers and waveforms keep their colours, album covers stay as they are, and the start-up logo stays dark. The choice is kept when the player is off

### Look

- BACKGROUND COLOR in MY SETTINGS colours the deck screen's title strip as well as the list headers, as the stock player colours its title bar. The eight colours are new muted shades, like the faces of the lit keys, and turn light with THEME LIGHT
- Soft rounded corners on the quick pads, pop-ups, the KEY chip and the SHORTCUT page's buttons, like the lit buttons
- The header row of the lists has rounded top corners, like the keys above it
- The rekordbox button at the top of the screen shows the rekordbox logo

### PERFORM and hot cues

- PERFORM LAYOUT in UTILITY: COMPACT, as before, or LARGE, with bigger keys closer to the stock player: four hot cue pads with BANK, back and forward jumps of 1 to 32 beats with RELOOP/EXIT, and eight loop pads from 1/4 to 32 beats
- GATE CUE in UTILITY: ON, as before, or OFF, so a hot cue pressed while paused plays on, as on the stock player
- Quick pads (the quick hot cue view): one tap on NEXT CUE opens them, the next two switch to BEAT JUMP and BEAT LOOP, and a fourth closes them, in place of the double tap. The NEXT CUE box shows which pads are open and still counts the bars to the next cue. Also on BROWSE, INFO and TAG LIST
- The quick pads follow PERFORM LAYOUT: eight wider pads with COMPACT, with no DELETE key (delete hot cues on PERFORM), or larger pads with a BANK key with LARGE
- The slim bar above the quick pads shows the track's waveform
- If the quick pads are open when you go to PERFORM, they come back when you close it, on the same pads (and the same BANK with LARGE)
- PERFORM: the track title, bar count and the other player's line start on one edge
- PERFORM: no waveform runs behind the track title and the bar count at the left of the band. Loops, hot cue flags and cue marks still show there

### Deck screen

- The screen draws 30 pictures a second instead of 20, on every page, so waveforms and lists move more smoothly. If a page gets too busy, it drops back to 20 for a few seconds
- The waveform moves in whole-pixel, even steps at every zoom, so it no longer pulses or jitters as it scrolls
- The waveform in the track position strip is 50 % taller and scaled to each track's loudest part
- KEY on the SHORTCUT page: AUTO (as exported, the default), Am or 8A (Camelot), for every key on the screens. The choice is kept when the player is off
- WAVE INFO on the SHORTCUT page: ON, as before, or OFF to hide the bar and beat count on the waveform (and, on PERFORM, the other player's line under it). The choice is kept when the player is off. TAP TEMPO BOX moves to the PLAYBACK panel
- NO BEAT GRID in the band at the top when the other player's track has no rekordbox analysis
- The band follows the other player while its CUE is held, and moves at the right speed inside its loops. The LINK INFO card says PLAYING during a CUE preview, as the player is heard
- When the other player jumps, as when its loop starts over, the phase meter and the band follow it at once, as on the stock player, instead of catching up. Between two players on Plus, each also tells the other where its loop ends, so the phase meter and the band loop with it

### Lists

- Full-screen browsing: swipe down on the rows of any list for 12 rows instead of 7: your USB, another player's USB, SD or rekordbox over LINK, TAG LIST, SEARCH results (hide the keyboard with SEARCH first) and UTILITY. The deck info folds into one line with the track's waveform, as at the bottom of SEARCH and TRACK FILTER. Swipe up to bring it back. Covers stay, also on SEARCH results, both columns grow on pages with a preview, and with INFO on, the info column grows to show the track's comment
- SEARCH and TRACK FILTER: the line along the bottom shows the loaded track's waveform, with the part already played dimmed. Its MASTER key, also on full-screen lists, works like the MASTER button: grey, or amber while this player is master
- Turning the rotary quickly rolls through the list, up to six rows a picture, instead of jumping
- MENU's panel over a full-screen list keeps the list full-screen, and swipes under it fold and unfold it
- The preview column's rows have the same height as the list's
- The selected row in every list is blue, like a lit tab. It was grey and looked like one more stripe
- Stripes run to the bottom of the page in every list with rows, and in pop-ups. The preview column's stripes are as easy to see as the list's
- LOAD PREVIOUS TRACK (MENU on the deck screen) has a header with the number of tracks and striped rows, and closes as soon as a track starts loading. The stock player leaves it open. With no earlier track it says "No earlier track to load"
- BROWSE > USB shows NO NAME for a drive whose export has no name, where the stock player leaves the line blank. The SHORTCUT page's title bar shows it too, for a track from that drive
- With rekordbox chosen and no computer on the link, the list says LOOKING FOR REKORDBOX..., then NO REKORDBOX ON LINK after 1.5 seconds. It said LOADING... for 20 seconds, then EMPTY; the stock player shows an empty list

### TRACK INFORMATION page

- The file format under the cover, such as "WAV 24-bit 48 kHz" or "MP3 320 kbps"
- The track's colour as a dot before the title
- The track's comment in its own row, scrolling when it is too long
- Long titles and values shrink to fit before they are cut short

### Files

- WAV files with an extensible header play, where the stock player refuses them with E-8305. The audio must still be 16 or 24-bit, 44.1 or 48 kHz, mono or stereo

### Error messages

- When a file is refused (E-8305), the ERROR card says why, such as the sample rate or bit depth, and what to do about it
- When a file cannot be read (E-8302), the card says whether it is missing, damaged, incomplete or empty, or the stick has file system errors
- The ERROR card no longer shows the stock player's sentence for a moment before the error code

### Language

- COMMENT (in the full-screen INFO column) and "No earlier track to load" follow the player's LANGUAGE setting
- In English in every language: the ERROR card's reasons, like the stock player's error texts, and NO USB, NO REKORDBOX ON LINK, LOOKING FOR REKORDBOX... and NO BEAT GRID

### Fixes

- After CALL takes you to a memory loop while the deck is paused, the CALL keys keep their arrows; they turn into 1/2X and 2X once the loop plays, as on the stock player
- On a large FAT32 stick whose free space was never counted, the screen could ignore taps for about a minute after start-up while the player counted it. Plus counts in larger steps, so the screen keeps answering, and writes nothing to the stick
- With USB chosen and no stick in, the list says NO USB at once, as on the stock player. It said LOADING... for 5 seconds, then EMPTY
- A track without rekordbox analysis no longer shows the previous track's waveform in the track position strip, above the quick pads or along the bottom of the list pages. It shows the stock player's waveform, which fills in as the track plays
- With QUANTIZE greyed out, as with no track loaded, the badge shows the beat value that is set, such as 1/4, as on the stock player. It always showed 1
- The phase meter type and MS READOUT on the SHORTCUT page are kept when the player is off. They went back to the defaults at every start
- PERFORM: the lit BEAT JUMP keys no longer have bright blue specks round their arrows and letters, and no waveform dots stay beside the track title after a track loads
- SEARCH results show their artist, BPM, KEY and TIME at once. They waited until the rotary was turned
- A box from the list no longer stays over the top row of the SEARCH keyboard
- On a long LINK session the player stops asking for another player's waveform, its own 3-BAND waveform or LINK INFO after 8 tries without an answer, until the track changes, and reads nothing in the background while a track loads or just after a USB stick goes in

### Screen flashes

- Opening a list from the deck screen or PERFORM no longer shows an empty page first. A list page shows only once its rows are ready, so SEARCH no longer flashes 0 TRACKS or No tracks found while you type
- Loading a track from a list no longer flashes a cleared deck panel or the previous track's title: the list stays until the deck screen can show the new track
- Coming back from PERFORM, the title row no longer blinks empty, and the cover no longer turns into the disc a second or two after a track loads
- The blue lamp on USB or LINK no longer goes out for a moment after PERFORM, SHORTCUT or TRACK FILTER
- Tabs and lamps change with their page: the new tab no longer lights over the old list (BROWSE and TAG LIST, MENU pop-ups), and the LINK lamp no longer lights over USB rows
- TAG LIST no longer opens with grey discs or without its count, BROWSE from the deck no longer opens with an empty right column, and closing a list no longer shows the deck with a grey disc. Another player's slow list says LOADING... at once
- With LINK chosen and no other player, LOOKING FOR PLAYERS... shows at once, without a blank page first
- The TRACK INFORMATION page no longer shows for a moment without its rows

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
