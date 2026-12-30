# Change log

## Dashboard and OLED updates · December 2026

### Hosted dashboard

- Added password setup, recovery with the original owner key and logout from Settings. Returning browsers can stay signed in.
- Added failed-login throttling and session revocation after a password reset.
- Removed the duplicate gear icon. Use Settings in the bottom navigation.

### ESP32 firmware

- Shortened hold-to-select from one second to 500 ms. A tap still moves the highlight.
- Added startup hearts, a blinking kitten, falling kibble and a manual-feed completion heart.
- Repacked the local dashboard without the gear icon. Upload the sketch to update the local screen and dashboard.

## Firmware 2.5.2

- Added confirmed history clearing while preserving daily totals, saved meals and duplicate-meal protection.
- Compressed the local dashboard to reduce OTA image size.

## Firmware 2.5.1

- Added phone and network clock checks, an RTC battery reminder and an explicit Automatic feeding option under Offline.

## Firmware 2.5.0

- Separated scheduling from network connectivity. Saved meals can run in both Offline and Online modes.
- Added timed Wi-Fi retries, idle light sleep, modem sleep and direct hotspot settings.

[Project overview](README.md) · [Online setup](firmware/online/README.md) · [Firmware guide](firmware/GUIDE.md)
