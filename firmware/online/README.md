# Rezukhie's feeder | Online access

The same dashboard runs directly from the ESP32 or on a Cloudflare Workers Free site. One Worker and one in-memory Durable Object relay live requests. Cloudflare requires a hosting account and a SQLite-backed class on Free. No database queries, accounts for visitors, or stored meals on the server. Secrets are stored as Worker secrets. The ESP32 keeps the meal plan, history and passwords. Commands travel through the hosting provider, which must be trusted.

## Direct setup

1. Upload the complete cat_feeder_v2 sketch after verifying the build. Keep USB accessible. Use an OTA-capable partition with enough room for the HTTPS build.
2. Tap to open the menu, hold Offline, tap twice to highlight Wi-Fi control, then hold one second.
3. Join CatFeeder using the password shown on the OLED, including any custom hotspot password. Open http://192.168.4.1 and choose Settings. Keep other devices off this private network. Use direct access for OTA, motor tests, calibration, clock setting and pairing.
4. If you want online access, pair as described below before saving network credentials. Under Wi-Fi, save the phone's 2.4 GHz hotspot name and password. The setup hotspot closes. Switch your phone hotspot back on. A tablet or laptop is useful if the phone disables its own hotspot while joining CatFeeder.
5. Select Online to join saved Wi-Fi. After a failed 15-second attempt the radio rests for five minutes by default. Select Online again to retry immediately. Both modes run enabled meals with a valid clock.

## First publication

Requires Node.js 22+ and a Cloudflare Workers Free account with a workers.dev subdomain. Use a unique Worker name in wrangler.jsonc if you already have a Worker of that name. From this folder in PowerShell run:

    node test.mjs
    npx wrangler@4 login
    npx wrangler@4 deploy

Only the public dashboard and relay code are deployed. No feeder access is possible until both secrets are set. Generate two different private keys in a local terminal using the following command twice. Keep them in a password manager.

    node -e "console.log(require('node:crypto').randomBytes(32).toString('hex'))"

Paste each at its matching secret prompt. Never put them into Git, HTML, chat or URLs.

    npx wrangler@4 secret put DEVICE_KEY
    npx wrangler@4 secret put OWNER_KEY

In the direct dashboard open Settings > Online access. Enter the workers.dev URL and DEVICE_KEY and press Pair. Then save the hotspot under Wi-Fi or tap the feeder button to exit setup. Open the published HTTPS URL in your phone browser and enter OWNER_KEY. It stays in session storage until you forget it or close the tab. Rotate compromised keys using the same secret commands. Pair again if the device key changes.

## Verification

With the hopper empty check the home connection indicator and verify history before testing one small feed. Turn off the phone hotspot and wait for Online: waiting. Commands must not replay after reconnection. If a command times out, check history before trying again. The relay accepts only short-lived requests, and a failed reply does not prove that the motor stayed idle. A valid clock within a few seconds of internet time is needed for online control. Automatic schedules use the local RTC even without the relay.

The relay polls using outbound HTTPS and verifies certificates with the ESP-IDF trust bundle. There is no port forwarding. The free tier has daily limits. Close the online tab when done. If quotas are exceeded use direct access. Never rely on the network Stop button for immediate physical stopping.
