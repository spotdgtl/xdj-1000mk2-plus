# XDJ-1000MK2 Plus

**Current version: 1.0.1 (build 179)**, released 29 November 2026. See [what's new](CHANGELOG.md) and [all releases](https://github.com/spotdgtl/xdj-1000mk2-plus/releases).

> [!IMPORTANT]
> **Early testers: going back to the stock firmware.** If you updated with your original `XDJ1KMK2.UPD` to go back to stock and the player stayed on XDJ-1000MK2 Plus, your USB stick was not the problem: our instructions were wrong. The player skips a file of the same version as the one it runs, so nothing was written. Download patcher 1.0.1 from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest) and follow [How to go back to the stock firmware](#how-to-go-back-to-the-stock-firmware). If you want to stay on Plus, there is nothing to do: 1.0.1 makes the same build 179.

Enhanced firmware for the Pioneer XDJ-1000MK2. It gives the touch screen a new look and adds features the stock player does not have:

- The second player's waveform on your screen, so you can see whether two tracks are lined up
- Key sync and key shift
- Beat jump, beat loop and all eight hot cues on one PERFORM page
- Longer beat jumps and a wider range of loops
- A 3-band waveform
- BPM, key and length together in every track list, with faster browsing
- A SHORTCUT page for the settings you change most

## Before and after

| Stock | Plus |
|---|---|
| ![Stock deck screen](img/stock-deck.png) | ![New deck screen](img/deck.png) |
| ![Stock PERFORM screen](img/stock-perform.png) | ![New PERFORM page](img/perform.png) |
| ![Stock track list](img/stock-browse.png) | ![New track list](img/browse-list.png) |

## Features

### Second player's waveform on screen

The track playing on the linked player appears in a band above your own waveform, along with its BPM, key and SYNC status. You can see what the other player is doing without looking across at it.

Both waveforms use the same scale and follow the same zoom, so when the two tracks are in time their beats line up on screen, and when they drift apart you can see it happen.

![Deck screen with the second player's waveform above](img/deck.png)

### Beat alignment read-out

A small read-out shows how far apart the two players are. It is there for the last fine adjustments, when the difference is too small to see in the waveforms but can still be heard.

### Phase meters

The top of the deck screen has three views. Choose one on the SHORTCUT page.

| Type 1 | Type 2 | Type 3 |
|:---:|:---:|:---:|
| <img src="img/phase-meter-1.png" width="270" alt="Phase meter type 1"> | <img src="img/phase-meter-2.png" width="270" alt="Phase meter type 2"> | <img src="img/phase-meter-3.png" width="270" alt="Phase meter type 3"> |

### Key sync

Tapping the key shifts your track to the nearest key that works with the track on the linked player. Tapping it again returns the track to its original key.

The key display always shows what you are hearing, and its colour tells you whether the two tracks are in compatible keys: green when they are, grey when they are not, and amber when something has changed, such as a new track on the other player, and the match should be checked.

![Key display states](img/keysync.png)

### Key shift

You can change the key of a track by hand, one semitone at a time, up to six semitones up or down, without changing its tempo. Hold **TIME MODE / AUTO CUE** and press a **TRACK SEARCH** button: forward raises the key, back lowers it. Holding TIME MODE and pressing **MASTER TEMPO** returns the track to its original key.

Key shift works while MASTER TEMPO is on. The amount of shift is shown in amber after the key, for example "Am +2", so you always know when a track is not playing in its original key.

### Wider, smoother waveform

The waveform uses more of the screen, so you see further ahead in the track, and it scrolls smoothly.

### 3-band waveform

A third waveform style, 3-BAND, joins BLUE and RGB. It shows the bass, mids and highs of the track as separate layers, which makes kicks, vocals and breakdowns easier to tell apart. The style you choose applies to your own waveform and to the second player's waveform above it.

### Beat jump, beat loop and hot cues on one page

The PERFORM page holds all three at once, so there is no need to switch between pad modes in the middle of a mix. All eight hot cues are visible together, each showing where in the track it sits.

![PERFORM page](img/perform.png)

### Expanded beat jump and beat loop

Beat jump has its own row of pads, from 1 to 32 beats, with clear back and forward controls. A playing loop can be moved by up to 32 beats, where the stock player stops at 4.

Beat loop runs from 1/4 beat to 32 beats, where the stock player offers 1/2 to 16.

### BPM, key and length together in every track list

Every track shows its BPM, key and length side by side, without choosing which one to display. The track that is loaded is highlighted, so you always know where you are in the list.

![Track list](img/browse-list.png)

### Track info beside the list

The INFO page keeps the track list on screen and shows the details of the selected track next to it: BPM, key, length, artist, and how many hot cues and memory cues it has. You can check a track without leaving the list.

![Track info beside the list](img/info.png)

### Faster lists with reversible sorting

Lists appear faster when you browse. Tapping the sort name at the top of a list reverses its order, for example to see the highest BPM first.

### TAP TEMPO BOX

With TAP TEMPO BOX switched on, tapping the tempo range on screen steps through ±6, ±10, ±16 and WIDE. The switch is on the SHORTCUT page and is remembered when the player is turned off.

### SHORTCUT page

Pressing the SHORTCUT button opens one page with the settings you are most likely to change during a set: the waveform colour (BLUE, RGB or 3-BAND), the phase meter type, the beat alignment read-out, TAP TEMPO BOX, hot cue auto load and the quantize beat value. On the right are direct jumps to the track list, playlists, search and matching tracks.

![SHORTCUT page](img/shortcut.png)

### Touch shortcuts

Several items on screen respond to a tap, so you can change them without opening a menu.

| Tap this | What happens |
|---|---|
| The time display | Switches between the time remaining and the time played |
| The tempo range (±10) | Steps to the next tempo range: ±6, ±10, ±16, WIDE. TAP TEMPO BOX must be switched on in the SHORTCUT page |
| The BPM | Switches the BPM between one decimal place (128.0) and two (128.00) |
| The key | Turns key sync on, which shifts your track to a key that works with the second player's track. Tap again to return to the original key |
| The band at the top of the deck screen | Steps through its three views: the second player's waveform, phase meter type 1 and phase meter type 2 |
| The sort name at the top of a track list | Reverses the order of the list, for example highest BPM first |

### Start-up screen

The start-up screen is a single white Pioneer DJ logo on black.

![Start-up screen](img/boot.png)

## How to install

No firmware is provided here. You download the official firmware from AlphaTheta yourself, and a small patcher turns it into XDJ-1000MK2 Plus on your own Mac.

You need a Mac, a USB stick formatted as FAT32, and an XDJ-1000MK2.

1. Download the official **v1.45** firmware from the [XDJ-1000MK2 Firmware page](https://support.alphatheta.com/en-US/articles/4404821857945) and unzip it. You will have a file named `XDJ1KMK2.UPD`.
2. Download the patcher from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest). It is the file named `xdj-patch-` followed by the version number, for example `xdj-patch-1.0.1.py`.
3. Open Terminal and run the patcher on the firmware file, using the name of the file you downloaded:

   ```
   python3 ~/Downloads/xdj-patch-1.0.1.py ~/Downloads/XDJ1KMK2.UPD
   ```

   The first time, macOS may offer to install Apple's Command Line Tools. Accept, then run the command again.
4. The patcher checks your file, and writes the new firmware to a folder named `XDJ1KMK2-plus` next to it. Your original file is left untouched; keep it, as it is how you go back.
5. Copy `XDJ1KMK2.UPD` from the `XDJ1KMK2-plus` folder to the top level of the USB stick. Do not rename it.

Then update the player, following the official [Firmware Update Guide](https://support.alphatheta.com/en-US/articles/4413945754649):

1. Turn the player off and disconnect everything from it: USB stick, LINK cable and computer.
2. Hold **IN** and **RELOOP/EXIT** and turn the power on.
3. When the screen asks for a USB storage device, release the buttons and insert the stick.
4. Wait for the progress bar to finish, about three minutes. Do not turn the power off during the update.
5. When the screen says the update is completed, turn the player off, remove the stick and turn it on again.

Repeat for each player.

## Versions and updates

Each release has a version number, such as 1.0, followed by a build number in brackets. The [releases page](https://github.com/spotdgtl/xdj-1000mk2-plus/releases) lists every version with what changed in it, newest first, and [CHANGELOG.md](CHANGELOG.md) holds the same list.

To see which version you downloaded, look at the patcher's file name, or run it with `--version`:

```
python3 ~/Downloads/xdj-patch-1.0.1.py --version
```

The patcher also prints its version each time it runs.

To update to a newer version, download the new patcher and repeat the install steps with the same official `XDJ1KMK2.UPD` file. There is no need to go back to the stock firmware first.

To be told about new versions, open the **Watch** menu at the top of this page on GitHub, choose **Custom** and tick **Releases**.

## How to go back to the stock firmware

The patcher makes the file that takes your player back to the official v1.45 firmware. You need patcher 1.0.1 or newer and your original `XDJ1KMK2.UPD`, the file you downloaded from AlphaTheta.

1. Download the patcher from the [latest release](https://github.com/spotdgtl/xdj-1000mk2-plus/releases/latest) if you have an older one.
2. Open Terminal and run the patcher with `--revert` in front of your original file:

   ```
   python3 ~/Downloads/xdj-patch-1.0.1.py --revert ~/Downloads/XDJ1KMK2.UPD
   ```

   It writes the file to a folder named `XDJ1KMK2-revert` next to your original, which is left untouched. This takes a second.
3. Copy `XDJ1KMK2.UPD` from the `XDJ1KMK2-revert` folder to the top level of the USB stick, replacing the one that is there. Do not rename it.
4. Update the player with the same steps as when you installed. When it is done, the player starts with the official v1.45 firmware.

Repeat for each player. To install XDJ-1000MK2 Plus again later, follow the install steps as usual.

### Why your original file is not enough

The player only rewrites its firmware when the file on the stick has a newer version than the one it runs, or when the file is marked to be installed anyway. XDJ-1000MK2 Plus is built on v1.45, so a player running it reads your original file as the same version and skips it. Nothing is written, whichever USB stick you use. The Plus file carries that mark, which is how it went in over v1.45.

`--revert` puts the same mark on a copy of your original file: one character in its header, and the checksum that covers it. The firmware inside is AlphaTheta's v1.45, byte for byte.

## Credits

Key shift and the 3-band waveform build on work from the [XDJ Mod Studio](https://github.com/inter55/xdj-mod-studio) project (MIT License, copyright (c) 2026 XDJ-700 Mods contributors).

## License

XDJ-1000MK2 Plus is released under the [MIT License](LICENSE). The license covers this project's own work only, not Pioneer DJ / AlphaTheta firmware.

## Please note

This changes the firmware of your player and is done at your own risk. It is an independent project and is not affiliated with, or supported by, Pioneer DJ or AlphaTheta.

---

Screenshots were captured in an emulator.
