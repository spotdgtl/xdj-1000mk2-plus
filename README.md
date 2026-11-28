# XDJ-1000MK2 UI Redesign

A replacement interface for the Pioneer XDJ-1000MK2 touch screen. It gives the player a new look and adds features the stock player does not have, including a view of the second player's waveform, key sync and a single-page performance layout.

## Before and after

| Stock | Redesign |
|---|---|
| ![Stock deck screen](img/stock-deck.png) | ![Redesigned deck screen](img/deck.png) |
| ![Stock PERFORM screen](img/stock-perform.png) | ![Redesigned PERFORM page](img/perform.png) |
| ![Stock track list](img/stock-browse.png) | ![Redesigned track list](img/browse-list.png) |

## Features

### Second player's waveform on screen

The track playing on the linked player appears above your own, along with its BPM, key and SYNC status. Both waveforms use the same scale, so when the two tracks are in time their beats line up on screen.

### Beat alignment read-out

A small read-out shows how far apart the two players are, for fine adjustments that are too small to see in the waveforms. Tapping the top of the screen switches between the second player's waveform and the phase meters.

### Key sync

Tapping the key shifts your track to the nearest key that works with the track on the linked player. Tapping it again returns the track to its original key.

The key display always shows what you are hearing, and its colour tells you whether the two tracks are in compatible keys: green when they are, grey when they are not, and amber when something has changed and the match should be checked.

![Key display states](img/keysync.png)

### Wider, smoother waveform

The waveform is wider and scrolls smoothly, and comes in three colour styles. Hot cues, memory cues and loops are marked directly on it.

### Countdown to the next cue

A countdown shows how many bars remain until the next cue.

### Tempo master highlight

When your player is the tempo master, its BPM and MASTER button turn amber, so the master is easy to spot at a glance.

### Beat jump, beat loop and hot cues on one page

The PERFORM page holds all three, so there is no need to switch between pad modes. Beat jump has clear back and forward controls and works over longer distances while a loop is playing. Hot cue pads take the colour of their cue.

### BPM, key and length in every track list

Every track shows its BPM, key and length. Keys that work with the track on the linked player are highlighted in green.

### Played tracks marked

Tracks you have already played are marked in the list, so they are easy to skip.

### Faster browsing

Lists load faster. Tapping the sort name at the top reverses the order, and holding and turning the browse knob jumps through the list by letter.

### Touch shortcuts

Several items on screen can be tapped directly.

| Tap | Result |
|---|---|
| Time | Remaining or elapsed time |
| Tempo range | Changes the tempo range |
| BPM | Shows more or less detail |
| Key | Key sync on or off |
| Top of the screen | Second player's waveform or phase meters |
| Sort name in a list | Reverses the list |

---

This is an independent project and is not affiliated with Pioneer DJ or AlphaTheta. No firmware files are provided. Screenshots were captured in an emulator.
