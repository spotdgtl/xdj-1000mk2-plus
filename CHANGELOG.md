# What's new

## 1.3.7, 28 December 2026

[Download 1.3.7](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/tag/v1.3.7) or open your existing 1.3 or newer Mac or Windows app online. Patch the official v1.45 `XDJ1KMK2.UPD` again to update the player.

### New

- The small player’s progress bar flashes red with 30 seconds left and speeds up at 15 seconds, just like NEEDLE COUNTDOWN
- When you pause, the small player shows PAUSED and the playhead turns red. It also shows LOADING and LOOP, and displays the error code during EMERGENCY LOOP when available

### Small player

- Choose one or two decimal places for BPM on the deck screen and the small player follows
- Both views show the same track number. Four- and five-digit numbers leave room for TIME or REMAIN
- The touch area now covers the whole MASTER button

### TAG LIST and BROWSE

- Open TAG LIST without a USB stick and the full message fits beside the preview. The headings line up with BROWSE and the message appears in your selected language again
- In SEARCH, “No tracks found” stays centred when you close the keyboard
- Turn the encoder while a BPM filter refreshes and the cursor stays on the track you’ve selected

### Fixes

- With NEXT CUE set to NAMES, tracks with an active memory loop now show their cue names again. Previously, one active loop could make the whole track show bar counts instead
- Swapping USB sticks now refreshes the waveform overview even when both libraries use the same track IDs. This works over LINK too
- Cue points, loops and waveforms stay aligned on long recordings over LINK
- Fixed a case where pressing OUT with QUANTIZE on at slow speeds could leave the loop open
- On exFAT drives, a full save queue no longer drops an earlier save. If a metadata write fails, the player stops writing until you reconnect the drive. After reconnecting, check that your cues were saved

### Patcher apps

- If you installed 1.3.7 before the cue name fix, patch the official v1.45 file again with the updated patcher and reinstall it on your player. The version stays at 1.3.7 (build F158)
- The Mac, Windows and Python patchers all include 1.3.7 for offline use
- If you already have the Mac app, open it online to get the update

## 1.3.6, 27 December 2026

[Download 1.3.6](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/tag/v1.3.6) or open your existing 1.3 or newer Mac or Windows app online. Patch the official v1.45 `XDJ1KMK2.UPD` again to update the player.

### New

- The end-of-track warning is back. The lights either side of NEEDLE COUNTDOWN flash with 30 seconds left and speed up at 15 seconds
- SHORTCUT now shows a preview of each of the three PHASE METER options

### Deck screen and INFO

- INFO opens with the details already loaded for the track. The comment and track count can fill in a moment later
- With MS READOUT on, the timing difference only shows while both players are playing or looping. Pause or cue either player and it disappears until you start playing again

### BROWSE and sorting

- When you reverse a playlist sorted by RATING, the track you select loads and stays highlighted when you return to BROWSE, on USB and over LINK
- Fixed a case where the USB player showed the full playlist even though the BPM filter was still on
- The headings in BESIDE TITLE, COLUMNS and SORT line up with the rows below

### Fixes

- With QUANTIZE set to 1, pressing OUT before playback reaches the IN point could leave the loop open. The player now remembers that press
- Fixed a jump forward in the other player’s waveform just after a loop returns to the start
- If the 3-BAND overview is missing from your USB export, the player can now use the track’s detailed 3-BAND waveform to draw it
- The title strip and headers keep their colour when you eject the USB stick and switch to rekordbox during the same session

### Patcher apps

- The Mac, Windows and Python patchers all include 1.3.6 for offline use
- If you already have the Mac app, open it online to get the update

## 1.3.5, 27 December 2026

[Download the 1.3.5 patcher](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/tag/v1.3.5) or open your existing 1.3 or newer Mac or Windows app online. Patch the official v1.45 `XDJ1KMK2.UPD` again to update the player.

### New

- Matching keys now show in green when you’re using just one player. Load a track in Gm and you’ll see Gm, Bb, Cm and Dm in green. The matches follow KEY SHIFT too
- Press MENU in a track list, or MENU then SORT in a playlist, to see BESIDE TITLE, COLUMNS and SORT together
- INFO now shows DATE ADDED under the artwork when the date is available

### BROWSE and sorting

- Under BESIDE TITLE, pick FOLLOW SORT to see what you’re sorting by, ARTIST to keep the artist there or REKORDBOX to use the extra field you chose for your USB stick
- Switch ARTIST off in COLUMNS to give long titles more room
- The heading you’re sorting by turns blue. Tap it to reverse the order
- Sort by KEY and the tracks run in Camelot order, 1A, 1B, 2A, 2B and so on, even if you use classic key names
- Over LINK, matching keys follow the other player if it’s the master, then the linked player you’ve selected. Played and tagged tracks keep their own colour across the whole row

### Look

- In LIGHT, tracks you’ve played show in violet. Matching keys are a darker green so you can still see them on the blue selection
- Hot cue colours are a little darker in LIGHT. The colours in DARK stay the same

### Patcher apps

- The Mac and Windows patchers are now 1.3.5 too. The 1.3, 1.3.3 and 1.3.4 apps offer the update themselves
- The Mac, Windows and Python patchers all include 1.3.5 if you’re patching offline

### Fixes

- Track ratings display correctly in BROWSE
- Reversing a long list over LINK now works across pages
- Unzipping the Mac patcher with a third-party utility could leave the app with a broken signature. The new ZIP fixes this

## 1.3.4, 26 December 2026

[Download the 1.3.4 patcher](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/tag/v1.3.4) or open your 1.3 or 1.3.3 app while online to update it. Patch the official v1.45 `XDJ1KMK2.UPD` again and update the player from USB.

### Waveforms

- BLUE, RGB and 3-BAND now use smoother edges to reduce flashing on thin peaks as the main waveform scrolls. This applies at all five zoom levels in DARK and LIGHT.
- Loud peaks in BLUE and RGB keep their shape. The tallest peaks in 3-BAND now use the same height range.
- The upper waveform shows the linked player’s hot cues as lettered flags and memory cues as red triangles.
- You can change **WAVEFORM COLOR** in SHORTCUT before inserting a USB drive or loading a track.

### Browsing and performance

- In **BROWSE**, turn on **INFO** and leave a track selected for a moment. Long artist, album and genre names scroll automatically in both the 7-row and 12-row views. Short values stay still.
- Press **MENU** inside a playlist to open **COLUMNS** directly.
- The COMPACT quick pads now match PERFORM. Choose a beat jump size, then tap **BACK** or **FWD**. Both views remember the same size.
- With **HOT CUE COLOR** on, pads use lighter shades of the colours you set in rekordbox. Letters and times turn white on darker pads.

### Fixes

- **NEXT CUE** now shows memory cue names after you change tracks. Named cues also count correctly in linked lists and the readout for the other player’s next memory cue.
- Track details load faster over LINK when the quick pads are open. Returning from TAG LIST shows the tagged tracks again.
- The player retries missing 3-BAND overview data and shows an error if a track fails to load with E-8302.

## 1.3.3, 23 December 2026

Install it with the 1.3.3 patcher, or with the 1.3 one: it fetches 1.3.3 by itself when you patch with internet. Use the same official `XDJ1KMK2.UPD`.

### New

- Track lists show each track's rekordbox colour as a small square before the BPM. Switch it with COLOR under MENU > COLUMNS
- USB AUTO BROWSE: the library opens by itself when you plug in a USB drive and no track is loaded. Set it to OFF in UTILITY to open it yourself, as before
- Tag a track and a TAGGED badge confirms it beside the title, then shrinks to a small tag icon. Untag it and the badge says UNTAGGED. This works on the deck screen, INFO, LINK INFO and PERFORM
- TAG TRACK/REMOVE now also tags the loaded track from PERFORM and from LINK INFO
- The top waveform shows when the other player is in a loop
- WAVEFORM COLOR on the SHORTCUT page can be changed with no track loaded, as long as a USB drive is in

### Waveforms

- Waveforms are drawn the way the CDJ-3000 draws them, in BLUE, RGB and 3-BAND, on the deck screen, PERFORM and the other player's band
- Waveforms, beat marks, cues and loop edges scroll in finer steps
- Your own waveform is taller, with higher peaks, and the other player's is a little shorter, closer to the CDJ-3000's proportions
- Track position strips show finer detail, and the bass is no longer hidden behind the highs in 3-BAND
- The waveform is easier to see inside a loop
- The top waveform no longer steps back when a loop restarts
- TYPE 2 phase meter rulers move more smoothly
- The waveforms follow beat jumps, short loops and cue presses more closely, on your own player and the linked one
- When a linked player brakes to a stop, its waveform slows down smoothly with it
- The waveform keeps moving while INFO and BROWSE open
- A new track starts once its waveform is on the screen

### PERFORM and hot cues

- COMPACT: hot cues are on the top row and BEAT JUMP on the bottom, as in LARGE
- COMPACT BEAT JUMP: pick a size from 1 to 32, then tap BACK or FWD
- LARGE: hot cue keys are equal in size, with DELETE CUE on the left and BANK on the right
- With HOT CUE COLOR on, hot cues use softer versions of their rekordbox colours
- Hot cues that hold a loop have a round infinity mark
- Where a memory cue and a hot cue share a spot, the triangle sits in front and the letter moves clear of it
- Delete mode is easier to read

### Look

- MASTER is red-orange, as on the CDJ-3000, with a slimmer MASTER PLAYER banner in new lettering
- PHASE METER ON MASTER is now called LINK DISPLAY ON MASTER in UTILITY. Your HIDE or SHOW setting stays the same
- LINK INFO is redesigned, with MASTER and SYNC tags, play or pause, track colour and star rating. Your own track's details now include its genre
- A track in the TAG LIST shows its whole row in the tag colour, not just the title. In the LIGHT theme that colour is now raspberry
- The SEARCH text sits in a box, with the number of results beside it
- LIGHT theme: softer boxes and keys, black highs in 3-BAND, deeper RGB colours, beat marks as thin as in DARK, and clearer memory cues, PERFORM keys and TRACK FILTER numbers
- LIGHT theme: the selected row in lists is a lighter blue
- The PLAYER number box has a softer outline

### Patcher apps

- The Mac and Windows patchers are now 1.3.3 too. The 1.3 apps offer the update themselves
- Patching again replaces your older Plus file, so you no longer have to move the `XDJ1KMK2-plus` folder first
- If the check for newer firmware fails, the patcher says so and tells you which version it made
- Clearer messages when you choose a zip file or an already patched file

### Fixes

- Swiping a full-screen list or INFO page no longer presses the hidden SYNC or MASTER key
- NEXT CUE set to NAMES: the track title stays in the title row, tracks with coloured memory cues or memory loops show their names, and names stay correct after you set a hot cue
- Cue names longer than 40 characters scroll to the end
- Long scrolling titles are no longer cut off in full-screen lists
- Full-screen lists with TRACK FILTER on no longer lose rows or details while you scroll
- Fast CUE taps no longer slow the waveforms down
- The key box no longer flashes when INFO closes
- INFO shows the track number even when the list's total isn't known
- LIGHT theme with BACKGROUND COLOR set to RED: the track title is now white, as with the other colours
- The first tap on LINK shows the other player's library sooner
- LINK lists keep up better with fast scrolling: BPM, key and time fill in sooner, from the top row down. It works best with 1.3.3 on both players
- A full-screen LINK list stays full screen when you jump by letter
- When the other player changes track, its old key and old waveform no longer show with the new track
- Key sync always compares with the track the other player has loaded now
- TRACK FILTER TAP is remembered when the player is off
- A last-moment TRACK FILTER change is no longer lost when you close the page
- Holding RESET on the TRACK FILTER page also turns MATCH MASTER off, and CLEAR MY TAG works without opening MY TAG first
- MATCH MASTER filters by BPM only when the master's track has no key, and says so
- Holding TAG TRACK/REMOVE in the TAG LIST works as a long press again
- Tagging a track no longer brings up the loop size on the waveform. It shows once you turn or push the rotary with TAG TRACK/REMOVE held
- 256 kbps MP3s show the right bit rate
- Saving to a damaged exFAT drive is refused instead of risking a write in the wrong place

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
