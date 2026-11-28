# XDJ-1000MK2 UI Redesign

A replacement interface for the Pioneer XDJ-1000MK2 touch screen. It redraws every screen of the player and adds a view of the other deck, key sync, a single-page performance layout and a faster browser.

## Before and after

| Stock | Redesign |
|---|---|
| ![Stock deck screen](img/stock-deck.png) | ![Redesigned deck screen](img/deck.png) |
| ![Stock PERFORM screen](img/stock-perform.png) | ![Redesigned PERFORM page](img/perform.png) |
| ![Stock track list](img/stock-browse.png) | ![Redesigned track list](img/browse-list.png) |

## Deck screen

The waveform is wider and scrolls smoothly, and can be shown in three colour styles. Hot cues, memory cues and loops are marked directly on it, and a countdown shows how many bars remain until the next cue.

When the deck is the tempo master, its BPM and MASTER button are highlighted in amber, so the master is easy to spot at a glance.

## Other deck

The track playing on the other player is shown above your own, along with its BPM, key and SYNC status. The two waveforms are drawn to the same scale, so when the decks are in time their beats line up on screen.

A small read-out shows how far apart the two decks are, for fine adjustments that are too small to see in the waveforms. Tapping the top of the screen switches between the other deck's waveform and the phase meters.

## Key sync

Tapping the key shifts the deck to the nearest key that works with the track on the other deck. Tapping it again returns the track to its original key.

The key display always shows what you are hearing, and its colour tells you whether the two decks are in compatible keys: green when they are, grey when they are not, and amber when something has changed and the match should be checked.

![Key display states](img/keysync.png)

## PERFORM page

Beat jump, beat loop and hot cues are all on one page, so there is no need to switch between pad modes. Beat jump has clear back and forward controls and works over longer distances while a loop is playing. Hot cue pads take the colour of their cue.

## Browsing

Every track shows its BPM, key and length. Keys that work with the track on the other deck are highlighted in green, and tracks you have already played are marked so they are easy to skip.

Lists load faster, and tapping the sort name at the top reverses the order. Holding and turning the browse knob jumps through the list by letter.

## Touch shortcuts

Several items on screen can be tapped directly.

| Tap | Result |
|---|---|
| Time | Remaining or elapsed time |
| Tempo range | Changes the tempo range |
| BPM | Shows more or less detail |
| Key | Key sync on or off |
| Top of the screen | Other deck's waveform or phase meters |
| Sort name in a list | Reverses the list |

---

This is an independent project and is not affiliated with Pioneer DJ or AlphaTheta. No firmware files are provided. Screenshots were captured in an emulator.
