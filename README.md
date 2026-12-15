# XDJ-1000MK2 Plus

**Current version: 1.3**, released 8 December 2026. See [what's new](CHANGELOG.md) and [all releases](https://github.com/spotdgtl/xdj-1000mk2-plus/releases).

<a href="https://ko-fi.com/spotdgtl"><img src="https://img.shields.io/badge/Buy%20me%20a%20coffee-FF5E5B?style=flat&logo=githubsponsors&logoColor=white" height="28" alt="Buy me a coffee"></a>

Tips help keep new features and fixes coming.

A free firmware upgrade for the Pioneer XDJ-1000MK2. It redesigns the touch screen and adds:

- The other player's waveform and remaining time on your screen
- Key sync, key shift and Camelot keys
- Beat jump, beat loop and all eight hot cues on one page, with compact or large pads
- Quick pads for hot cues, loops and jumps on the deck screen
- Jumps and loops up to 32 beats, and loops set with the rotary
- A 3-band waveform, a taller track overview and a larger time display
- BPM, key, length and artist in every track list
- Full-screen browsing with a swipe
- A full-screen TRACK FILTER with MY TAG
- Track details beside the list and on a TRACK INFORMATION page
- Album covers in the ALBUM list
- exFAT USB sticks, with cues saved to them
- WAV files the stock player refuses
- Error messages that say what is wrong and how to fix it
- An instant vinyl release
- A light theme for every screen
- The title strip and list headers in your BACKGROUND COLOR
- A SHORTCUT page, and the new screens in your language

## Contents

| | |
|---|---|
| **Deck screen** | [Dual Waveform](#see-the-other-player-on-your-screen) · [Remaining Time](#see-the-other-player-on-your-screen) · [MS Readout](#see-the-other-player-on-your-screen) · [Phase Meters](#pick-from-three-phase-meters) · [Key Sync](#match-keys-with-one-tap) · [Key Shift](#shift-the-key-by-hand-a-semitone-at-a-time) · [Camelot Keys](#show-keys-as-camelot-numbers-or-classic-names) · [Wide Waveform](#see-more-in-the-waveforms) · [Tall Overview](#see-more-in-the-waveforms) · [3-Band Waveform](#see-more-in-the-waveforms) · [Large Time Display](#read-the-time-and-your-real-tempo-at-a-glance) · [Sync Tempo Display](#read-the-time-and-your-real-tempo-at-a-glance) |
| **Hot cues and loops** | [Perform Page](#beat-jump-beat-loop-and-all-eight-hot-cues-on-one-page) · [Perform Layout](#choose-compact-or-large-pads-on-the-perform-page) · [Gate Cue](#choose-how-hot-cues-play-from-pause) · [Quick Pads](#open-hot-cues-loops-and-jumps-without-leaving-the-deck-screen) · [32-Beat Jump & Loop](#jump-and-loop-up-to-32-beats) · [Rotary Loop](#set-and-resize-loops-with-the-rotary-without-looking) · [Instant Vinyl Release](#get-back-to-full-speed-the-moment-you-let-go-of-the-jog) |
| **Browsing** | [Full Track Lists](#see-bpm-key-length-and-artist-in-every-track-list) · [Column Switches](#choose-which-columns-the-track-list-shows) · [Full-Screen Browsing](#browse-full-screen-with-a-swipe) · [Album Covers](#see-album-covers-in-the-album-list) · [Browse Info](#see-a-tracks-details-while-you-browse) · [Track Info Page](#see-everything-about-the-loaded-track-on-one-page) · [Track Filter](#find-tracks-by-bpm-key-rating-colour-and-my-tag) · [My Tag Filter](#filter-by-your-rekordbox-my-tags) · [Fast Browsing & Reverse Sort](#browse-faster-and-reverse-any-sort-with-a-tap) |
| **Settings and touch** | [Light Theme](#choose-a-dark-or-light-screen) · [Themed Headers](#colour-the-title-strip-and-list-headers) · [Shortcut Page](#reach-the-settings-you-change-most-from-one-page) · [Tap Tempo Box](#tap-the-screen-to-change-things-without-a-menu) · [Touch Controls](#tap-the-screen-to-change-things-without-a-menu) · [Languages](#read-the-new-screens-in-your-own-language) · [Custom Boot Logo](#put-your-own-logo-or-picture-on-the-start-up-screen) |
| **Files and errors** | [exFAT Support](#use-exfat-usb-sticks-and-save-cues-to-them) · [WAV Extensible Support](#play-wav-files-the-stock-player-refuses) · [Error Reasons](#see-why-a-track-will-not-load-and-what-to-do) · [Emergency Loop Alert](#clear-emergency-loop-warnings) |
| **Getting started** | [How to Install](#how-to-install) · [Updates](#updates) · [Back to Stock](#how-to-go-back-to-the-stock-firmware) · [Support the Project](#support-the-project) · [What's New](CHANGELOG.md) |

## Before and after

| | Stock | Plus |
|---|---|---|
| **DECK SCREEN** | ![Stock deck screen](img/stock-deck.png) | ![New deck screen](img/deck.png) |
| **PERFORM** | ![Stock PERFORM screen](img/stock-perform.png) | ![New PERFORM page](img/perform.png) |
| **TRACK LIST** | ![Stock track list](img/stock-browse.png) | ![New track list](img/browse-list.png) |
| **TRACK FILTER** | ![Stock TRACK FILTER screen](img/stock-filter.png) | ![New TRACK FILTER screen](img/filter.png) |
| **SHORTCUT** | ![Stock SHORTCUT screen](img/stock-shortcut.png) | ![New SHORTCUT page](img/shortcut.png) |

## Features

### See the other player on your screen

The linked player's waveform scrolls in a band above yours, with its BPM, key and SYNC status. Both share one scale and zoom, so beats in time line up and drift is easy to see. The title row shows the other player's time left, such as "-2:23", in red for the last 30 seconds, and a small read-out shows how many milliseconds apart the beats are, for nudges too small to see. If the other player's track has no rekordbox analysis, the band says NO BEAT GRID.

![Deck screen with the second player's waveform above](img/deck.png)

### Pick from three phase meters

Choose a view for the top of the deck screen on the SHORTCUT page.

| Type 1 | Type 2 | Type 3 |
|:---:|:---:|:---:|
| <img src="img/phase-meter-1.png" width="270" alt="Phase meter type 1"> | <img src="img/phase-meter-2.png" width="270" alt="Phase meter type 2"> | <img src="img/phase-meter-3.png" width="270" alt="Phase meter type 3"> |

### Match keys with one tap

Tap the key to shift your track to the nearest key that fits the other player's; tap again to go back. The key shows what you hear: green when the keys match, grey when they do not, amber when something changed, such as a new track on the other player.

![Key display states](img/keysync.png)

### Shift the key by hand, a semitone at a time

Hold **TIME MODE / AUTO CUE** and press **TRACK SEARCH** forward or back to shift the key a semitone, up to six either way, at the same tempo. Hold TIME MODE and press **MASTER TEMPO** to return to the original key. The shift shows in amber after the key, such as "Am +2", and works with MASTER TEMPO on.

### Show keys as Camelot numbers or classic names

Set **KEY** on the SHORTCUT page to **AUTO** (as exported, the default), **Am** (classic names) or **8A** (Camelot). Every key on the screens follows it, and key sync and the key colours work with Camelot exports too.

### See more in the waveforms

The waveform uses more of the screen and scrolls smoothly: the screen draws 30 pictures a second instead of 20, and the waveform moves in even, whole-pixel steps. The track position strip's waveform is 50 % taller and scaled to each track's loudest part, so breakdowns and drops are easy to spot. 3-BAND joins BLUE and RGB: it draws bass, mids and highs in separate layers, so kicks and vocals stand out, on your waveform and the other player's.

### Read the time and your real tempo at a glance

The time digits are 12 % larger, with the milliseconds beside them. With SYNC on, TEMPO shows the tempo you are playing at, with your slider's position in grey beneath it, such as "SLIDER +1.40": where you land when SYNC goes off. The tempo range badge uses the stock colours.

### Beat jump, beat loop and all eight hot cues on one page

PERFORM shows all three at once, so you never switch pad modes mid-mix. Each hot cue shows where it sits in the track, and a pad darkens under your finger when the press is taken.

![PERFORM page](img/perform.png)

### Choose compact or large pads on the PERFORM page

The page above is the **COMPACT** layout. For bigger keys, set **PERFORM LAYOUT** in UTILITY to **LARGE**, closer to the stock player: four hot cue pads with BANK for A–D and E–H, eight loop pads from 1/4 to 32 beats, and a key that swaps the hot cues for back and forward jumps of 1 to 32 beats.

![PERFORM page, LARGE layout](img/perform-large.png)

### Choose how hot cues play from pause

From pause, a hot cue plays only while you hold it and returns to the cue when you let go. To have it play on, as on the stock player, set **GATE CUE** in UTILITY to **OFF**.

### Open hot cues, loops and jumps without leaving the deck screen

Tap **NEXT CUE** and hot cue pads A to H replace the track position strip. Tap again for BEAT JUMP (back and forward, 1 to 32 beats), again for BEAT LOOP (1/4 to 32 beats), and once more to close them. The NEXT CUE box shows which pads are open and still counts the bars to the next cue. A slim bar above the pads shows the track's waveform and hot cues; tap it to search. The arrow at the right closes the pads at any time. PERFORM hides them, and they come back when you close it. With PERFORM LAYOUT set to LARGE, the pads are larger, with a BANK key. NEXT CUE works the same on BROWSE, INFO and TAG LIST.

![Quick pads with hot cues A to H](img/quick-hotcue.png)

| BEAT JUMP | BEAT LOOP |
|:---:|:---:|
| <img src="img/quick-jump.png" width="400" alt="Quick pads in BEAT JUMP"> | <img src="img/quick-loop.png" width="400" alt="Quick pads in BEAT LOOP, with a 4-beat loop playing"> |

### Jump and loop up to 32 beats

Beat jump has its own row of pads, 1 to 32 beats, and a playing loop moves by up to 32 beats (stock: 4). Beat loop runs from 1/4 to 32 beats (stock: 1/2 to 16). Under rekordbox control over USB, the pads follow rekordbox and the 32-beat loop pad is greyed.

### Set and resize loops with the rotary, without looking

1. Hold **TAG TRACK/REMOVE** and turn the rotary to pick a size, 1/4 to 32 beats.
2. Still holding, push the rotary to start the loop.
3. Turn the rotary while it plays to resize it.
4. Hold **TAG TRACK/REMOVE** and push the rotary again to leave the loop.

While you hold the button, the waveform shows "LOOP n BEATS", with a green ON while the loop plays. A short press still tags the track.

![Loop size shown on the waveform](img/loop.png)

### Get back to full speed the moment you let go of the jog

In VINYL mode, letting go of the jog or pressing PLAY brings the track straight back to full speed, right where you let go. **VINYL SPEED ADJUST** still sets how fast PAUSE slows it down. Choose **INSTANT** or **KNOB** (the stock behaviour) under VINYL RELEASE on the SHORTCUT page.

### See BPM, key, length and artist in every track list

Every track shows its BPM, key and length, and the artist beside the title, in larger text. The selected row is blue, the loaded track is highlighted, and track numbers show in full, up to five digits.

![Track list](img/browse-list.png)

### Choose which columns the track list shows

Press MENU in a track list to switch ARTIST, BPM, KEY and TIME on or off. The title takes the room you free, and a list sorted by BPM or KEY always shows that column.

![COLUMNS panel](img/columns.png)

### Browse full screen with a swipe

Swipe down on a list's rows to fold the deck info into one line, as at the bottom of SEARCH and TRACK FILTER: track number, time left, waveform, BPM and a MASTER key that works like the MASTER button. The list grows from 7 rows to 12, covers included. Swipe up on the rows to bring the deck info back. Every list folds: BROWSE, lists over LINK, TAG LIST, UTILITY and SEARCH results (hide the keyboard with SEARCH first). On pages with a category list and a preview, both columns grow.

![Full-screen browsing](img/browse-full.png)

With INFO on, swipe on the rows, not the info column; the info column grows to show the track's comment.

![Full-screen browsing with INFO on](img/info-full.png)

### See album covers in the ALBUM list

BROWSE > ALBUM shows each album's cover, from its first track, where the stock player shows a disc, also in an artist's albums and over LINK. An album without a cover keeps the disc.

### See a track's details while you browse

With INFO on in BROWSE, the selected track's BPM, key, length, rating, cue counts, artist, album and genre appear beside the list, all at once when you stop scrolling.

![Track info beside the list](img/info.png)

### See everything about the loaded track on one page

INFO on the deck screen shows the loaded track's artist, album, length, BPM, key, rating, genre, list number and cue counts on one page. The file format sits under the cover, such as "WAV 24-bit 48 kHz", and the track's colour shows as a dot before the title. A comment gets its own row and scrolls if it is long. Open the album or genre from here to go to its list.

![TRACK INFORMATION page](img/info-page.png)

### Find tracks by BPM, key, rating, colour and MY TAG

Hold **TRACK FILTER** in a track list for a full-screen filter page with large buttons:

- **BPM** and **RANGE**: step them with − and +, or tap the BPM to type it. The range runs from ±0 to ±10 %, with the span shown.
- **KEY**: all 24 keys at once; tap one to outline the keys that mix with it.
- **RATING**, **COLOR** and **MY TAG**, with **CLEAR** to switch every tag off.
- **MASTER PLAYER** takes the BPM and key from the master player.

Tick the lines you want. **MATCHES** counts the tracks that fit, past 999 too, and **CLOSE** lists them.

![TRACK FILTER page](img/filter.png)

### Filter by your rekordbox My Tags

MY TAG on the filter page shows your four rekordbox My Tag categories side by side. Tick the tags you want and set each category to **AND** (all of them) or **OR** (any of them).

![MY TAG page](img/mytag.png)

### Browse faster and reverse any sort with a tap

Lists open and scroll faster, redrawing only the rows that change, and a quick turn of the rotary rolls through them. A list appears once its rows are ready, never as an empty page first. After a jump through a list, the titles appear at once and the BPM, key and length follow together. Loading a track never waits for the list. Tap the sort name at the top of a list to reverse it, such as highest BPM first.

### Choose a dark or light screen

Set **THEME** in UTILITY to **LIGHT** to turn every screen light, or keep **DARK**, the default. Coloured keys, markers and waveforms keep their colours, album covers stay as they are, and the start-up logo stays dark. The choice is kept when the player is off.

| | DARK | LIGHT |
|---|---|---|
| **DECK SCREEN** | ![Deck screen in DARK](img/dark-deck.png) | ![Deck screen in LIGHT](img/light-deck.png) |
| **PERFORM** | ![PERFORM page in DARK](img/dark-perform.png) | ![PERFORM page in LIGHT](img/light-perform.png) |
| **TRACK LIST** | ![Track list in DARK](img/dark-browse.png) | ![Track list in LIGHT](img/light-browse.png) |

### Colour the title strip and list headers

In BROWSE, press **BACK** until the list shows USB, then press **MENU** for MY SETTINGS and choose **BACKGROUND COLOR**: PINK, RED, ORANGE, YELLOW, GREEN, AQUA, BLUE or PURPLE. The deck screen's title strip and the header row of every list take the colour, in muted shades like the faces of the lit keys, so titles stay easy to read. With THEME set to LIGHT, they turn light with the rest of the screen. The header row's top corners are rounded like the keys above it. DEFAULT COLOR leaves them uncoloured.

| DECK SCREEN | TRACK LIST |
|:---:|:---:|
| <img src="img/header-deck.png" width="400" alt="Deck screen with the title strip in GREEN"> | <img src="img/header-list.png" width="400" alt="Track list with the header row in GREEN"> |

![The title strip in each BACKGROUND COLOR, in DARK and LIGHT](img/header-colours.png)

### Reach the settings you change most from one page

SHORTCUT opens the settings you change most during a set:

- **DISPLAY**: phase meter, waveform colour, MS READOUT and WAVE INFO (the bar and beat count on the waveform, such as BAR 45.1, and on PERFORM the other player's line under it)
- **PLAYBACK**: hot cue auto load, quantize beat value, VINYL RELEASE and TAP TEMPO BOX
- **BROWSE**: the track list, playlists, search, matching tracks, MY SETTINGS and the key style

Each switch shows both choices, with the one in use lit.

![SHORTCUT page](img/shortcut.png)

### Tap the screen to change things without a menu

| Tap | To |
|---|---|
| The time | Switch between time remaining and time played |
| The tempo range | Step through ±6, ±10, ±16 and WIDE (TAP TEMPO BOX on) |
| The BPM | Show one or two decimal places |
| The key | Turn key sync on or off |
| The band at the top | Step through the other player's waveform and phase meters 1 and 2 |
| NEXT CUE | Open the quick pads, switch them to BEAT JUMP and BEAT LOOP, then close them |
| A list's sort name | Reverse the order |

### Use exFAT USB sticks and save cues to them

The player reads exFAT sticks and drives, 64 GB and larger included, as well as FAT32, and saves hot cues and memory points to them as the stock player does to FAT32.

- No limit on how many different tracks you load: we loaded 5,000 in a row.
- Keep some free space: on a nearly full exFAT stick a hot cue save can fail.
- The stick you update the player from must still be FAT32.

Built on the exFAT layer of Audi Étoffe's [XDJ-1000MK2 Firmware Patcher](https://github.com/AudiEtoffe/xdj-1000mk2-firmware-patcher), which reads exFAT sticks; Plus adds saving.

### Play WAV files the stock player refuses

Some programs write WAV files with an extensible header, even for plain stereo audio, and the stock player refuses them (E-8305). Plus plays them if the audio is 16 or 24-bit, 44.1 or 48 kHz, mono or stereo.

### See why a track will not load, and what to do

Errors appear in an ERROR card on the deck screen. Where the stock player shows only "Unsupported file format." or a bare code, the card says what is wrong and what to do:

- **Sample rate too high / too low**: convert to 44.1 or 48 kHz
- **Bit depth too high / too low / not supported**: convert to 16 or 24-bit
- **Too many channels**: only mono or stereo files play
- **Floating-point WAV / WAV is not PCM audio**: convert to 16 or 24-bit PCM
- **AIFF type not supported**: convert to standard AIFF or WAV
- **Not an MP3 (Layer III) file**: convert to MP3 or WAV
- **WAV / AIFF file is damaged**: re-export or re-download it
- **File not found on the stick**: re-export it from rekordbox
- **File is damaged or incomplete**: re-export or re-copy it
- **The stick has file system errors**: back it up and reformat it
- **File is empty (0 bytes)**: re-export or re-copy it

Other errors keep the stock text. Like the stock texts, these are in English only.

### Clear EMERGENCY LOOP warnings

If the player goes into EMERGENCY LOOP, for example when a track can no longer be read over LINK, a red EMERGENCY LOOP bar under the track position strip tells you why it is repeating.

### Read the new screens in your own language

The messages Plus adds follow the LANGUAGE setting in UTILITY: English, Chinese (Simplified and Traditional), Czech, Danish, Dutch, French, German, Greek, Hungarian, Italian, Japanese, Korean, Portuguese, Russian, Spanish, Swedish and Turkish. A few short labels, such as NO USB and NO BEAT GRID, stay in English.

### Put your own logo or picture on the start-up screen

Replace the white Pioneer DJ start-up logo with your own logo, or a picture that fills the 800 × 480 screen (see [How to install](#1-patch-the-firmware)).

![Start-up screen](img/boot.png)

## How to install

No firmware is provided here. You download the official firmware from AlphaTheta, and a small patcher turns it into XDJ-1000MK2 Plus on a Mac, Windows PC or Linux computer.

**You need:** a FAT32 USB stick and the official **v1.45** firmware from the [XDJ-1000MK2 Firmware page](https://support.alphatheta.com/en-US/articles/4404821857945). Unzip it to get `XDJ1KMK2.UPD`.

### 1. Patch the firmware

**On a Mac**

1. Download `XDJ-Plus-Firmware-Patcher-1.3.zip` from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest), unzip it and move the app to Applications. It needs macOS 12 or newer and is notarised by Apple.
2. Open it, drop in `XDJ1KMK2.UPD` and click **Patch Firmware File**.
3. Click **Show in Finder** and copy `XDJ1KMK2.UPD` from the new `XDJ1KMK2-plus` folder to the top level of the USB stick. Do not rename it.

**On Windows**

1. Download `XDJ-Plus-Firmware-Patcher-1.3.exe` from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest). It runs on 64-bit Windows 10 and 11, with nothing to install.
2. Open it. It is not signed yet, so if Windows says "Windows protected your PC", click **More info**, then **Run anyway**.
3. Drop in `XDJ1KMK2.UPD` and click **Patch Firmware File**.
4. Click **Show in Explorer** and copy `XDJ1KMK2.UPD` from the new `XDJ1KMK2-plus` folder to the top level of the USB stick. Do not rename it.

**On Linux**

Use the Python script below, or build the command-line patcher from the [patcher](patcher) folder. You need a C compiler, Python 3 (on Debian or Ubuntu: `sudo apt install build-essential python3`) and `xdj-patch-1.3.py` from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest):

```
git clone https://github.com/spotdgtl/xdj-1000mk2-plus.git
cd xdj-1000mk2-plus/patcher
./build-linux.sh ~/Downloads/xdj-patch-1.3.py
./build/xdj-plus ~/Downloads/XDJ1KMK2.UPD
```

The new file is in the `XDJ1KMK2-plus` folder next to your original. For a start-up logo or picture, add `--logo` and a PNG before the file name.

Your original file is left untouched. Keep it: it is how you go back.

<details>
<summary><b>Use your own start-up logo or picture</b></summary>

<br>

In the Mac or Windows app, click **Choose Image…** or drop an image on the preview before you patch; **Use Default** brings back the Pioneer DJ logo. The image's shape decides how it is used:

- **A wide logo**, about three times as wide as tall or wider, such as 600 × 100, sits centred on black and fades in like the stock logo.
- **Any other image fills the 800 × 480 screen**, scaled and cropped equally on both sides, as the preview shows, without the fade.

Colours are simplified to fit, so flat artwork looks cleanest; transparent areas show as black. A picture with too much detail to fit is refused, and nothing is written. Tested in the emulator only.

</details>

<details>
<summary><b>Prefer Terminal, or on Linux? Use the Python script</b></summary>

<br>

The script makes the same file as the app. Download `xdj-patch-1.3.py` from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest) and run:

```
python3 ~/Downloads/xdj-patch-1.3.py ~/Downloads/XDJ1KMK2.UPD
```

If macOS offers to install Apple's Command Line Tools, accept, then run the command again. The new file is in the `XDJ1KMK2-plus` folder next to your original. For a full-screen start-up picture, add `--fullscreen` and an 800 × 480 PNG:

```
python3 ~/Downloads/xdj-patch-1.3.py --fullscreen ~/Downloads/picture.png ~/Downloads/XDJ1KMK2.UPD
```

</details>

### 2. Update the player

As in AlphaTheta's [Firmware Update Guide](https://support.alphatheta.com/en-US/articles/4413945754649):

1. Turn the player off and unplug the USB stick, LINK cable and computer.
2. Hold **IN** and **RELOOP/EXIT** and turn the power on.
3. When the screen asks for a USB device, release the buttons and insert the stick.
4. Wait about three minutes for the update to finish. Do not turn the power off.
5. When it says the update is completed, turn the player off, remove the stick and turn it on again.

Repeat for each player.

## Updates

Download the new patcher from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest) and repeat the install steps with the same official `XDJ1KMK2.UPD`, without going back to the stock firmware first. [CHANGELOG.md](CHANGELOG.md) lists what changed in each version.

To hear about new versions, open the **Watch** menu at the top of this page, choose **Custom** and tick **Releases**.

## How to go back to the stock firmware

1. Copy your original `XDJ1KMK2.UPD`, the file you downloaded from AlphaTheta, to the top level of the USB stick, replacing the patched one. Do not rename it.
2. Update the player as when you installed. The update screen reads **MAIN Ver1.46 -> Ver1.45**; that is expected.

Repeat for each player. To check which firmware a player runs, open **UTILITY** and look at **VERSION No.**: Plus shows **Ver 1.45+**, the stock firmware **Ver 1.45**.

Once Plus is installed, the player accepts any `XDJ1KMK2.UPD` on the stick, older versions included, so only update with files you trust.

<details>
<summary><b>Installed 1.0 or 1.0.1 in November 2026?</b></summary>

<br>

Those first builds show **Ver 1.45** like the stock firmware, so the player skips your original file. Install 1.3 first, then go back as above.

</details>

## Support the project

XDJ-1000MK2 Plus is free. If it makes your sets better, you can [leave a tip](https://ko-fi.com/spotdgtl): tips go toward new features, bug fixes and answers to your questions. A tip is never required.

<a href="https://ko-fi.com/spotdgtl"><img src="https://img.shields.io/badge/Buy%20me%20a%20coffee-FF5E5B?style=flat&logo=githubsponsors&logoColor=white" height="28" alt="Buy me a coffee"></a>

## Credits

Loop sizing with the rotary, the instant vinyl release, WAV files with an extensible header and the reasons in the ERROR card follow features first made by CORTISOUL & KANIS-TA of [XDJmod.fyi](https://xdjmod.fyi). The code and the error texts in XDJ-1000MK2 Plus are our own.

Key shift and the 3-band waveform build on work from the [XDJ Mod Studio](https://github.com/inter55/xdj-mod-studio) project (MIT License, copyright (c) 2026 XDJ-700 Mods contributors).

exFAT support builds on the exFAT layer of the [XDJ-1000MK2 Firmware Patcher](https://github.com/AudiEtoffe/xdj-1000mk2-firmware-patcher) by Audi Étoffe (GNU General Public License, version 2 only, copyright (C) 2026 Audi Étoffe). Our modified version of that layer is published under the same licence in the [exfat-layer](exfat-layer) folder.

## License

XDJ-1000MK2 Plus is released under the [MIT License](LICENSE). The license covers this project's own work only, not Pioneer DJ / AlphaTheta firmware. The exFAT layer in the [exfat-layer](exfat-layer) folder is under the GNU General Public License, version 2 only (see its [LICENSE](exfat-layer/LICENSE) and [Credits](#credits)).

## Please note

This changes the firmware of your player and is done at your own risk. It is an independent project and is not affiliated with, or supported by, Pioneer DJ or AlphaTheta.

---

Screenshots were captured in an emulator. The cover art in them is made up for testing.
