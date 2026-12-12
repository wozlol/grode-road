# Grode Road

A procedural driving and destruction game for Linux handhelds and the web. Every place is made as you drive: cities, farms, forests, deserts, beaches and mountains, with treasure to find, things to smash and the odd saucer that wants your car.

Play it in the browser at https://woz.lol/groderoad/

## Builds

| Target | Command | Output |
|--|--|--|
| Linux handhelds (aarch64, PortMaster) | `sh build.sh sp` | `port/groderoad/groderoad.aarch64` |
| Web (Emscripten) | `sh build.sh web` | `build/web`, copied to `docs` for GitHub Pages |
| Mac test build | `sh build.sh mac` | `build/groderoad.mac` |

## Install on a handheld

Copy `port/GrodeRoad.sh` and the `port/groderoad` folder into the handheld's `roms/ports` folder, then refresh the game list. The included build is tested on an Anbernic RG35XX SP running Knulli.

## Controls

D-pad or stick steers, A gas, B brake, X rocket, Y view, L1 handbrake, R1 cruise, L2 and R2 camera distance, Select map, Start menu. Menu and Start together quit. Every button and key can be changed in Controls, or taught one by one with Learn Buttons.
