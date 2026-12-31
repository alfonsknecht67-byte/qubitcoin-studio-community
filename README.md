# Qubitcoin Studio – Community edition

Version 0.8.5.42 · © 2026 Mr. Bone

## [⬇ Download Qubitcoin Studio for Windows (ZIP, 55 MB)](https://github.com/alfonsknecht67-byte/qubitcoin-studio-community/raw/main/Qubitcoin-Studio-Community-0.8.5.42.zip)

A Windows app to mine DeQode on Testnet with your CPU, mine QHash on Mainnet with your graphics card in a pool, and try the Research Lab.
DeQode on Mainnet is locked ("coming soon") until it is live there.

## Install

1. [Download the ZIP](https://github.com/alfonsknecht67-byte/qubitcoin-studio-community/raw/main/Qubitcoin-Studio-Community-0.8.5.42.zip).
2. Extract the whole ZIP to a folder on drive C:.
3. Open `Qubitcoin Studio.exe` and click **Set up everything**.

The setup never starts mining. The full guide is `App\Guide.html` in the ZIP, also here as `Guide.html`.

**You need:** 64-bit Windows 10 (version 2004 or newer) or Windows 11, an Intel or AMD CPU with AVX2 and AES, 8 GB of memory (16 GB is better) and 25 GB of free space.

## Check your download

SHA-256 of the ZIP:

```
7f1905a138ad07533c3fbbd5b69d37b4a3d6f9cfcea15e3a3450be66729f7f45
```

In PowerShell: `Get-FileHash .\Qubitcoin-Studio-Community-0.8.5.42.zip`

## Windows may show a warning

Qubitcoin Studio is a private project and not code-signed, so Windows SmartScreen may say "Windows protected your PC". Only continue if you got the ZIP from this page and the checksum matches. Then click **More info → Run anyway**. Do not turn off your antivirus. If it reports a threat, stop and ask first.

Studio never asks for your seed or private keys.

## License

Qubitcoin Studio © 2026 Mr. Bone. All rights to Qubitcoin Studio reserved.

The CPU miner Trial 3+ is based on the official [qubitcoin-miner](https://github.com/super-quantum/qubitcoin-miner) and is free software under the GNU GPL, version 2. Its complete source code is in `source/trial3plus-miner`. The original authors keep their copyright. The changes are © 2026 Mr. Bone.

The patches for the bundled Qubitcoin node (MIT license) are in `source/node-turbo`. All other components are listed in `THIRD-PARTY-NOTICES.txt`.

No warranty. Mining uses a lot of electricity and puts load on your hardware. You use this software at your own risk.
