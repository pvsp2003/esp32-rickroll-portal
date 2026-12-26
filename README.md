# ESP32 Captive-Portal Rickroll 🎸

A harmless WiFi prank for the ESP32. It creates an open WiFi access point; when
someone connects, their phone's captive-portal check opens a page served by the
ESP32 that plays a short rickroll video **stored on the board itself** — no
internet required.

**It collects nothing.** No forms, no passwords, no logging. It's a joke, and a
nice demo of a WiFi soft-AP + DNS captive redirect + web server + on-board
LittleFS media storage.

> ⚠️ **The video is not included** in this repo (it's copyrighted). Add your own
> clip — see [Add a video](#add-a-video).

---

## How it works

- `WiFi.softAP()` brings up an open access point.
- A wildcard DNS server resolves every lookup to the board (`192.168.4.1`).
- The web server answers each OS connectivity-probe with a `302` redirect so the
  "sign in to network" captive flow is triggered.
- The captive page plays `/rr.mp4` from LittleFS (served from the board, offline).
- The iOS captive popup (Captive Network Assistant) is detected by its
  User-Agent and gets a tap-to-play page, since it blocks autoplay.

## Hardware

- Any classic ESP32 dev board (tested on ESP32-D0WD-V3, 4 MB flash).

## Build & flash

Using [arduino-cli](https://arduino.github.io/arduino-cli/) with the ESP32 core:

```bash
# compile
arduino-cli compile --fqbn esp32:esp32:esp32 rickroll_portal
# upload program (replace COMx / your serial port)
arduino-cli upload -p COMx --fqbn esp32:esp32:esp32 rickroll_portal
```

## Add a video

The sketch serves `/rr.mp4` from the board's LittleFS partition. Provide your own
short clip (keep it small — the filesystem partition is ~1.4 MB).

1. Put a short, low-res, mobile-friendly MP4 at `rickroll_portal/data/rr.mp4`.
   A good ffmpeg recipe (baseline profile + faststart plays in captive webviews):

   ```bash
   ffmpeg -i input.mp4 -c:v libx264 -profile:v baseline -level 3.0 \
     -pix_fmt yuv420p -vf "scale='min(480,iw)':-2" \
     -c:a aac -b:a 96k -movflags +faststart -y rickroll_portal/data/rr.mp4
   ```

2. Build a LittleFS image and flash it to the filesystem partition
   (offset `0x290000`, size `0x160000` on the default 4 MB layout):

   ```bash
   mklittlefs -c rickroll_portal/data -p 256 -b 4096 -s 1441792 littlefs.bin
   esptool --chip esp32 --port COMx --baud 460800 write-flash 0x290000 littlefs.bin
   ```

## Captive popup, by phone

The automatic "sign in" popup depends entirely on the phone's OS, not this code:

| Device | Auto-popup | Notes |
|---|---|---|
| iPhone / iPad | ✅ usually | iOS still uses an HTTP check; tap ▶ to play (iOS blocks autoplay in the popup). |
| Older / budget Android (~10 and earlier) | ✅ usually | Pops almost every time. |
| Modern flagship Android (S24, Pixel 8/9, Nothing, …) | ❌ often not | They only trust an **HTTPS** probe, which an ESP32 can't answer. |

On phones that don't auto-pop, just connect and open **`http://192.168.4.1`**
(or any plain-`http` site — the redirect catches it).

Why no fix for modern Android? Answering their HTTPS probe would require a forged
TLS certificate — i.e. real phishing. This project deliberately doesn't do that.
The standards-based alternative (RFC 8910 / DHCP Option 114) needs a custom DHCP
server and still isn't guaranteed across OEMs.

## Responsible use

- It's a **prank**: harmless payload, **no data collected**.
- Don't name the SSID after a real network or brand (no impersonation).
- Don't run it anywhere a fake "sign-in" page could cause real harm or confusion
  (airports, hospitals, etc.). Keep it to friends and your own space.
- Use it only where it's legal and welcome.

## License

MIT — see [LICENSE](LICENSE).
