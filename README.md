# Barber Unlocked

A small [VISE](https://github.com/letilav0/VISE) plugin for GTA VI story mode. It does two things:

1. **Every barber sells every style.** Signature styles no longer depend on which barber you visit. Jason's barbers sell all of Jason's styles, Lucia's sell all of hers, her make-up included. Nail salons sell every nail style that nail salons have.
2. **Jason can be clean-shaven.** In the barber's beard menu, on the **Standard** tab, the *Smart Stubble* tile becomes **Shaves**: it takes the beard off and leaves his skin.

No menu, no hotkeys, no settings. It adds no new items and no NPC styles, only what the game already has.

## Install

1. Close the game.
2. Copy `barber_unlocked.asi` into VISE's `plugins` folder.
3. Start the game and visit a barber.

To remove it, delete the file.

## Requirements

- GTA VI **1.0.2.1** (Xbox Series build). On another version the plugin does not recognise the game's code and leaves it alone.
- VISE. Tested with **VISE 0.9.8** on **VIctory Bogdy 3.1.0**. Other launchers that run VISE plugins may work, but have not been tested.

## Good to know

- The *Shaves* tile keeps its old picture, with stubble.
- A faint shadow stays on Jason's face: it is part of his skin texture.
- *Smart Stubble* itself is not available while the plugin is installed.
- The game saves the shave as its own *Smart Stubble*, so without the plugin Jason has that stubble again.
- Nail salons are new in this version and have not been checked in the game yet.
- Not checked yet: whether the shave looks right straight after loading a save. Please report it if it does not.
- Do not use it together with **ExtendedShops**, which changes the same shop code.
- Story mode only. Back up your saves before you try any mod.

Problems? Open an issue and attach `vise.log`. The plugin's lines start with `barber_unlocked:`.

## Türkçe

GTA VI hikâye modu için küçük bir VISE eklentisi:

1. **Her berber bütün stilleri satar**, imza stilleri ve Lucia'nın makyajları dahil. Tırnak salonları da bütün tırnak stillerini satar (oyunda henüz denenmedi).
2. **Jason temiz tıraş olabilir.** Berberde sakal menüsünün **Standart** sekmesindeki "Bakımlı Kirli Sakal" kutucuğu "**Tıraşlar**" olur ve sakalı tamamen alır. Küçük resmi eski haliyle kalır.

Kurulum: oyun kapalıyken `barber_unlocked.asi` dosyasını VISE'nin `plugins` klasörüne kopyala. Kaldırmak için dosyayı sil. ExtendedShops ile birlikte kullanma.

## Build

With MinGW-w64 on PATH: `./build.sh` (or `./build.sh test` to build the tests too).

## Credits and license

- **[ExtendedShops 1.1.2](https://github.com/iMex6K/ExtendedShops/tree/v1.1.2) by iMex6K** (GPL-3.0): the game addresses, the item lists and helper code this plugin is built on. This is not an official ExtendedShops project.
- [VISE](https://github.com/letilav0/VISE) by letilav0 (MIT), [MinHook](https://github.com/TsudaKageyu/minhook) by Tsuda Kageyu (BSD-2-Clause).
- Made by berkeflz-real with the help of Claude.

Licensed under the [GNU GPL v3](LICENSE). Third-party notices: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Unofficial and free. Not affiliated with Rockstar Games or Take-Two Interactive. No game files are included.
