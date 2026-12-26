# Code signing policy

**Status:** releases are not signed yet. We are applying to the SignPath Foundation open source program. If the project is accepted, signed releases will carry this attribution:

> Free code signing provided by [SignPath.io](https://signpath.io), certificate by [SignPath Foundation](https://signpath.org).

## Team roles
- Committers and reviewers: [DschaRevan](https://github.com/DschaRevan)
- Approvers: [DschaRevan](https://github.com/DschaRevan)

Part of the code is written with an AI assistant (commits by `claude`) at the maintainer's direction. Every release is published by hand by, or with the explicit approval of, the maintainer.

## Build origin
Only `AXG.exe` and `AXG-Host.exe`, built from this repository by [GitHub Actions](.github/workflows/derle.yml), will be signed. The build is reproducible: the same source and compiler give the same SHA-256. The bundled `WebView2Loader.dll` is Microsoft's own signed file and is not signed by us.

## Privacy
This program will not transfer any information to other networked systems unless specifically requested by the user or the person installing or operating it.

- The internet test runs only after the user starts it. It exchanges random test data with `speed.cloudflare.com` ([Cloudflare privacy policy](https://www.cloudflare.com/privacypolicy/)) and pings the user's modem, 1.1.1.1, 8.8.8.8 and 9.9.9.9.
- Pings are also sent during the pre-game check and, if the user turns it on, while monitoring a game.
- Results stay on the user's computer. The program has no account, telemetry or update check of its own.
- The window is drawn by Microsoft Edge WebView2, which is part of Windows and subject to the [Microsoft privacy statement](https://privacy.microsoft.com/privacystatement).

## System changes
Settings are changed only when the user presses the button for that change. The old value is saved first and can be restored from the same screen. Removal steps are in the [README](README.md#kaldırma).
