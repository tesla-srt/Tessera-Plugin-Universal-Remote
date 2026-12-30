# Universal Remote — Tessera Plugin

### C++ is untested, please follow up with any PR's

A configurable media remote tile for **Tessera** and **TileScreen**, inspired by Home Assistant's `universal-remote-card`.

## Features
- **5 Platform Presets:** Android TV, Apple TV, Roku, Fire TV, and Generic.
- **Swipe Touchpad:** Drag for continuous D-pad navigation, tap for Select/OK, and optional long-press action.
- **Repositionable Volume Controls:** Place volume buttons to the right, left, top, bottom, or hide them completely.
- **Customizable Top & Bottom Rows:** Up to 6 buttons per row using shorthand names or custom `icon|tap|hold|hold_ms` definitions.

## Shorthand Buttons
Leave `Top row buttons` or `Bottom row buttons` empty to use the platform defaults, or enter any combination of:
`back`, `power`, `home`, `menu`, `rewind`, `previous`, `play_pause`, `next`, `fast_forward`

## Custom Button Format
```text
mdi-icon|tap_action|hold_action|hold_ms