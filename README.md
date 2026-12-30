# Wine for Forever Launcher

The Wine source used by
[Forever Launcher](https://github.com/dorupopacaliman/ps5-forever), which runs
Battle.net and World of Warcraft on a jailbroken PlayStation 5. It is based on
Wine 11.0 from Valve's [Proton](https://github.com/ValveSoftware/Proton), with
changes for the PS5.

**Just want to play?** Download Forever Launcher from its
[releases page](https://github.com/dorupopacaliman/ps5-forever/releases/latest).
You don't need this repository.

## Building

This source is built as part of Forever Launcher, not on its own. The launcher
pins the exact commit it uses, and its build fetches it. See
[BUILDING.md](https://github.com/dorupopacaliman/ps5-forever/blob/main/ps5/release/BUILDING.md).

## PS5 changes

[documentation/ps5.md](documentation/ps5.md) has technical notes on voice input,
Windows setup, file write buffering and exit. Host tests are in
[loader/tests](loader/tests).

For Wine itself, see [winehq.org](https://www.winehq.org/). Please don't report
problems with this version to WineHQ.

## Licence

LGPL-2.1-or-later, like Wine. See [LICENSE](LICENSE) and
[COPYING.LIB](COPYING.LIB).
