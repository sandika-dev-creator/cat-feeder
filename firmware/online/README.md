# Rezukhie's feeder | Online access

[Open the hosted dashboard](https://rezukhie-feeder.rezukhielabs.workers.dev/) · [Return to the project](../../README.md)

## Signing in

<img src="../../docs/images/Dashboard_login.png" width="300" alt="Password sign-in and recovery controls">

| When | What to do |
|---|---|
| First visit | Enter the original **OWNER_KEY** once and choose a unique password. |
| Returning | Open the site in the same browser. Sign in with your password if prompted. |
| Shared device | Choose **Settings → Log out** before leaving. |
| Forgotten password | Select **Forgot password?** and use the original owner key. Resetting signs out every device. |

The browser receives a secure, HTTP-only cookie. It renews during use and expires after roughly a year of inactivity. Clearing browser data also removes it. The service keeps up to 16 active sessions and allows five failed login attempts per minute.

## How the connection works

The ESP32 keeps the schedule, feeding history and network settings. A Cloudflare Worker forwards live requests through a Durable Object. A separate Durable Object stores the password verifier, salt, failed attempt times and session digests. Keep both keys outside the repository.

## Direct setup

1. Upload the complete cat_feeder_v2 sketch after verifying the build. Keep USB accessible. Use an OTA-capable partition with enough room for the HTTPS build.
2. Tap to open the menu, hold Offline, tap twice to highlight Wi-Fi control, then hold half a second.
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

## Pairing

1. Connect to **CatFeeder** and open [the local dashboard](http://192.168.4.1).
2. In **Settings → Online access**, enter your Worker hostname and **DEVICE_KEY**. Select **Pair**.
3. Save the router or hotspot credentials under **Wi-Fi** and select **Online** on the OLED.
4. Open your HTTPS site and follow the sign-in steps above.

Rotating DEVICE_KEY requires pairing again. Rotating OWNER_KEY invalidates the login record and requires a new password.

## Updating an existing deployment

Run these commands from this folder after signing in to the correct Cloudflare account. Keep the current keys.

    node test.mjs
    npx wrangler@4 deploy --keep-vars

Changes confined to the hosted login need no firmware upload. After editing the shared dashboard, run `node pack-dashboard.mjs` from the firmware folder before compiling the ESP32 sketch.

## Verification

With the hopper empty check the home connection indicator and verify history before testing one small feed. Turn off the phone hotspot and wait for Online: waiting. Commands must not replay after reconnection. If a command times out, check history before trying again. The relay accepts only short-lived requests, and a failed reply does not prove that the motor stayed idle. A valid clock within a few seconds of internet time is needed for online control. Automatic schedules use the local RTC even without the relay.

The relay polls using outbound HTTPS and verifies certificates with the ESP-IDF trust bundle. There is no port forwarding. The free tier has daily limits. Close the online tab when done. If quotas are exceeded use direct access. Never rely on the network Stop button for immediate physical stopping.
