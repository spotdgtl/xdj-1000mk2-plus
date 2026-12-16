# XDJ-1000MK2 Plus

**Current version: 1.3.1**, released 16 December 2026. See [what's new](CHANGELOG.md) and [all releases](https://github.com/spotdgtl/xdj-1000mk2-plus/releases).

> [!WARNING]
> **Use at your own risk.** Plus changes your player's firmware. It is an independent project, not made or supported by Pioneer DJ or AlphaTheta. Test it before you play out, and keep your original update file so you can [go back to stock](#how-to-go-back-to-the-stock-firmware).

<a href="https://ko-fi.com/spotdgtl"><img src="https://storage.ko-fi.com/cdn/kofi2.png?v=3" height="50" alt="Buy me a coffee at ko-fi.com"></a>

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
- A full-screen TRACK FILTER with MY TAG, and MATCH MASTER to list the tracks that fit the master player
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
| **Deck screen** | [Dual Waveform](#see-the-other-player-on-your-screen) · [Remaining Time](#see-the-other-player-on-your-screen) · [MS Readout](#see-the-other-player-on-your-screen) · [Phase Meters](#pick-from-three-phase-meters) · [Key Sync](#match-keys-with-one-tap) · [Key Shift](#shift-the-key-by-hand-a-semitone-at-a-time) · [Camelot Keys](#show-keys-as-camelot-numbers-or-classic-names) · [Wide Waveform](#see-more-in-the-waveforms) · [Tall Overview](#see-more-in-the-waveforms) · [3-Band Waveform](#see-more-in-the-waveforms) · [Large Time Display](#read-the-time-and-your-real-tempo-at-a-glance) · [Sync Tempo Display](#read-the-time-and-your-real-tempo-at-a-glance) · [Hide Track Title](#hide-the-track-title) · [Memory Cue Names](#see-memory-cue-names-in-next-cue) |
| **Hot cues and loops** | [Perform Page](#beat-jump-beat-loop-and-all-eight-hot-cues-on-one-page) · [Perform Layout](#choose-compact-or-large-pads-on-the-perform-page) · [Gate Cue](#choose-how-hot-cues-play-from-pause) · [Quick Pads](#open-hot-cues-loops-and-jumps-without-leaving-the-deck-screen) · [32-Beat Jump & Loop](#jump-and-loop-up-to-32-beats) · [Rotary Loop](#set-and-resize-loops-with-the-rotary-without-looking) · [Instant Vinyl Release](#get-back-to-full-speed-the-moment-you-let-go-of-the-jog) |
| **Browsing** | [Full Track Lists](#see-bpm-key-length-and-artist-in-every-track-list) · [Column Switches](#choose-which-columns-the-track-list-shows) · [Full-Screen Browsing](#browse-full-screen-with-a-swipe) · [Album Covers](#see-album-covers-in-the-album-list) · [Browse Info](#see-a-tracks-details-while-you-browse) · [Track Info Page](#see-everything-about-the-loaded-track-on-one-page) · [Track Filter](#find-tracks-by-bpm-key-rating-colour-and-my-tag) · [Match Master](#list-the-tracks-that-fit-the-master-player) · [My Tag Filter](#filter-by-your-rekordbox-my-tags) · [Fast Browsing & Reverse Sort](#browse-faster-and-reverse-any-sort-with-a-tap) |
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

The linked player's waveform scrolls in a band above yours, on the same scale, so beats in time line up and drift is easy to see. The title row shows its BPM, key and time left, and a small read-out shows how many milliseconds apart the beats are. Its label, such as P1, is in that player's colour, and the eye beside it hides your track's title.

On the master player the band shows MASTER PLAYER, as on the stock player. To see the other player there too, set **PHASE METER ON MASTER** in UTILITY to **SHOW**.

![Deck screen with the second player's waveform above](img/deck.png)

### Pick from three phase meters

Choose a view for the top of the deck screen on the SHORTCUT page.

| Type 1 | Type 2 | Type 3 |
|:---:|:---:|:---:|
| <img src="img/phase-meter-1.png" width="270" alt="Phase meter type 1"> | <img src="img/phase-meter-2.png" width="270" alt="Phase meter type 2"> | <img src="img/phase-meter-3.png" width="270" alt="Phase meter type 3"> |

### Match keys with one tap

Tap the key to shift your track to the nearest key that fits the other player's; tap again to go back. Green means the keys match, grey that they do not, amber that something changed.

![Key display states](img/keysync.png)

### Shift the key by hand, a semitone at a time

Hold **TIME MODE / AUTO CUE** and press **TRACK SEARCH** to shift the key a semitone up or down, up to six, at the same tempo. Hold TIME MODE and press **MASTER TEMPO** to go back. The shift shows after the key, such as "Am +2".

### Show keys as Camelot numbers or classic names

Set **KEY** on the SHORTCUT page to **AUTO** (as exported), **Am** or **8A** (Camelot). Every key on the screens follows it.

### See more in the waveforms

The waveform is wider and scrolls smoothly, with thin beat marks as on the CDJ-3000X. An orange triangle marks where a loop starts. The track overview is taller, so breakdowns and drops are easy to spot. **3-BAND** joins BLUE and RGB, showing bass, mids and highs apart, on your waveform, the other player's and the track overview.

![Deck screen in 3-BAND](img/deck-3band.png)

### Read the time and your real tempo at a glance

Larger time digits, with the milliseconds beside them. With SYNC on, TEMPO shows the tempo you are playing at, and your slider's position beneath it, such as "SLIDER +1.40".

### Hide the track title

Tap the eye in the title strip, beside the other player's label, to hide the loaded track's title on the deck screen, for example when you play an unreleased track. Tap it again to show the title. The title comes back when you turn the player off.

### See memory cue names in NEXT CUE

Set **NEXT CUE** in UTILITY to **NAMES** and the NEXT CUE box shows the names of your memory cues (the last, the next and the one after) instead of bar counts. A long name scrolls. Tracks without named memory cues still show bars. Memory cues keep their rekordbox colours on the waveforms.

### Beat jump, beat loop and all eight hot cues on one page

PERFORM shows all three at once, so you never switch pad modes mid-mix. Each hot cue shows where it sits in the track.

![PERFORM page](img/perform.png)

### Choose compact or large pads on the PERFORM page

The page above is the **COMPACT** layout. For bigger keys, closer to the stock player, set **PERFORM LAYOUT** in UTILITY to **LARGE**: BEAT JUMP on the bottom row, and a top row that switches between hot cues and loops.

![PERFORM page, LARGE layout](img/perform-large.png)

### Choose how hot cues play from pause

From pause, a hot cue plays while you hold it. To have it play on, as on the stock player, tap the **GATE CUE** pill above A.HOT CUE, or set **GATE CUE** in UTILITY to **OFF**.

### Open hot cues, loops and jumps without leaving the deck screen

Tap **NEXT CUE** and hot cue pads A to H replace the track position strip. Tap again for BEAT JUMP, again for BEAT LOOP, and once more to close. A slim bar above the pads shows the waveform; tap it to search. The pads follow PERFORM LAYOUT and also work on BROWSE, INFO and TAG LIST.

![Quick pads with hot cues A to H](img/quick-hotcue.png)

| BEAT JUMP | BEAT LOOP |
|:---:|:---:|
| <img src="img/quick-jump.png" width="400" alt="Quick pads in BEAT JUMP"> | <img src="img/quick-loop.png" width="400" alt="Quick pads in BEAT LOOP, with a 4-beat loop playing"> |

### Jump and loop up to 32 beats

Beat jump runs from 1 to 32 beats, and a playing loop moves by up to 32 (stock: 4). Beat loop runs from 1/4 to 32 beats (stock: 1/2 to 16).

### Set and resize loops with the rotary, without looking

1. Hold **TAG TRACK/REMOVE** and turn the rotary to pick a size, 1/4 to 32 beats.
2. Still holding, push the rotary to start the loop.
3. Turn the rotary while it plays to resize it.
4. Hold **TAG TRACK/REMOVE** and push the rotary again to leave the loop.

While you hold the button, the waveform shows the loop size. A short press still tags the track.

![Loop size shown on the waveform](img/loop.png)

### Get back to full speed the moment you let go of the jog

In VINYL mode, letting go of the jog or pressing PLAY brings the track straight back to full speed. Choose **INSTANT** or **KNOB** (stock) under VINYL RELEASE on the SHORTCUT page.

### See BPM, key, length and artist in every track list

Every track shows its BPM, key, length and artist, in larger text, with the selected row in blue and the loaded track highlighted.

![Track list](img/browse-list.png)

### Choose which columns the track list shows

Press MENU in a track list to switch ARTIST, BPM, KEY and TIME on or off. The title takes the room you free.

![COLUMNS panel](img/columns.png)

### Browse full screen with a swipe

Swipe down on a list for 12 rows instead of 7; the deck info folds into one line with the waveform, time left, BPM and a MASTER key. Swipe up to bring it back. Every list folds, over LINK too.

![Full-screen browsing](img/browse-full.png)

With INFO on, the info column grows to show the track's comment. The deck's INFO page folds the same way, with five rows and the whole comment.

![Full-screen browsing with INFO on](img/info-full.png)

### See album covers in the ALBUM list

BROWSE > ALBUM shows each album's cover where the stock player shows a disc, also over LINK.

### See a track's details while you browse

With INFO on in BROWSE, the selected track's BPM, key, length, rating, cues, artist, album and genre appear beside the list.

![Track info beside the list](img/info.png)

### See everything about the loaded track on one page

INFO on the deck screen shows everything about the loaded track on one page, including its file format, such as "WAV 24-bit 48 kHz", its colour and its comment. Open the album or genre from here to go to its list.

![TRACK INFORMATION page](img/info-page.png)

### Find tracks by BPM, key, rating, colour and MY TAG

Hold **TRACK FILTER** in a track list for a full-screen filter page with large buttons:

- **BPM** and **RANGE**: step them with − and +, or tap the BPM to type it.
- **KEY**: all 24 keys at once; tap one to outline the keys that mix with it.
- **RATING**, **COLOR** and **MY TAG**, with **CLEAR** to switch every tag off.
- **MATCH MASTER**: the master player's BPM and key (see below).

Tick the lines you want. **MATCHES** counts the tracks that fit, and **CLOSE** lists them.

![TRACK FILTER page](img/filter.png)

On the deck screen, hold **TRACK FILTER** to open this page.

### List the tracks that fit the master player

Tap **MATCH MASTER** on the filter page to take the master player's BPM and key as you hear them. It follows the master's next track while it is on. For one-press access, set **TRACK FILTER TAP** in UTILITY to **MATCH MASTER**: a short press of TRACK FILTER on the deck screen then lists the matching tracks.

### Filter by your rekordbox My Tags

MY TAG shows your four rekordbox My Tag categories side by side. Tick the tags you want and set each category to **AND** or **OR**.

![MY TAG page](img/mytag.png)

### Browse faster and reverse any sort with a tap

Lists open as fast as on the stock player and scroll smoothly, also over LINK. Tap the sort name at the top of a list to reverse it, such as highest BPM first.

### Choose a dark or light screen

Set **THEME** in UTILITY to **LIGHT** for a light screen everywhere, or keep **DARK**. Colours, waveforms and covers stay as they are.

| | DARK | LIGHT |
|---|---|---|
| **DECK SCREEN** | ![Deck screen in DARK](img/dark-deck.png) | ![Deck screen in LIGHT](img/light-deck.png) |
| **PERFORM** | ![PERFORM page in DARK](img/dark-perform.png) | ![PERFORM page in LIGHT](img/light-perform.png) |
| **TRACK LIST** | ![Track list in DARK](img/dark-browse.png) | ![Track list in LIGHT](img/light-browse.png) |

### Colour the title strip and list headers

In BROWSE, press **BACK** until the list shows USB, press **MENU** and choose **BACKGROUND COLOR**. The title strip and list headers take the colour, in the stock player's shades. Over LINK, another player's lists show that player's colour.

| DECK SCREEN | TRACK LIST |
|:---:|:---:|
| <img src="img/header-deck.png" width="400" alt="Deck screen with the title strip in GREEN"> | <img src="img/header-list.png" width="400" alt="Track list with the header row in GREEN"> |

![The title strip in each BACKGROUND COLOR, in DARK and LIGHT](img/header-colours.png)

### Reach the settings you change most from one page

SHORTCUT opens the settings you change most during a set:

- **DISPLAY**: phase meter, waveform colour, MS READOUT and WAVE INFO
- **PLAYBACK**: hot cue auto load, quantize beat value, VINYL RELEASE and TAP TEMPO BOX
- **BROWSE**: the track list, playlists, search, matching tracks, MY SETTINGS and the key style

![SHORTCUT page](img/shortcut.png)

### Tap the screen to change things without a menu

| Tap | To |
|---|---|
| The time | Switch between time remaining and time played |
| The tempo range | Step through ±6, ±10, ±16 and WIDE (TAP TEMPO BOX on) |
| The BPM | Show one or two decimal places |
| The key | Turn key sync on or off |
| The eye beside P1 | Hide or show the track title |
| GATE CUE | Switch GATE CUE on or off |
| The band at the top | Step through the other player's waveform and phase meters 1 and 2 |
| NEXT CUE | Open the quick pads, switch them to BEAT JUMP and BEAT LOOP, then close them |
| A list's sort name | Reverse the order |

### Use exFAT USB sticks and save cues to them

Use exFAT sticks and drives as well as FAT32, and save hot cues and memory points to them.

- Keep some free space: on a nearly full exFAT stick a hot cue save can fail.
- The stick you update the player from must still be FAT32.

Built on the exFAT layer of Audi Étoffe's [XDJ-1000MK2 Firmware Patcher](https://github.com/AudiEtoffe/xdj-1000mk2-firmware-patcher), which reads exFAT sticks; Plus adds saving.

### Play WAV files the stock player refuses

Some programs write WAV files the stock player refuses (E-8305). Plus plays them if the audio is 16 or 24-bit, 44.1 or 48 kHz.

### See why a track will not load, and what to do

Where the stock player shows only "Unsupported file format." or a code, the ERROR card says what is wrong and what to do:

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

These are in English only.

### Clear EMERGENCY LOOP warnings

If the player goes into EMERGENCY LOOP, a red bar under the track position strip tells you why.

### Read the new screens in your own language

The new screens follow the LANGUAGE setting in UTILITY. A few short labels, such as NO USB, stay in English.

### Put your own logo or picture on the start-up screen

Replace the Pioneer DJ start-up logo with your own logo or a full-screen picture (see [How to install](#1-patch-the-firmware)).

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

From 1.3 on, you don't need to download anything new from GitHub:

- **New firmware:** when you patch, the app fetches the newest Plus build, checks that it comes from this project, and uses it. The header shows which build you get.
- **New app versions:** the Mac and Windows apps check for a newer version of themselves and ask before updating. Your files are not changed.

Then repeat the install steps with the same official `XDJ1KMK2.UPD`, without going back to the stock firmware first.

If you have 1.2 or older, download the 1.3 app from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest) once. The Python script and Linux patcher also fetch new firmware, but get new versions of themselves from the release page. [CHANGELOG.md](CHANGELOG.md) lists what changed in each version.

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

<a href="https://ko-fi.com/spotdgtl"><img src="https://storage.ko-fi.com/cdn/kofi2.png?v=3" height="50" alt="Buy me a coffee at ko-fi.com"></a>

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
