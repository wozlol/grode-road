# Grode Road

![Grode Road at night in the rain](docs/grode-road.jpg)

A procedural driving and destruction game for Linux handhelds and the web. The world is made as you drive: cities, farms, autumn woods, pine forests, deserts, beaches and mountains, each place different from the last. Find treasure, smash things, fly, and watch out for saucers that want your car.

Play it in your browser at https://woz.lol/groderoad/ or https://wozlol.github.io/grode-road/

## How to Play

Follow the arrow at the top of the screen to the treasure. The number under it is the distance. Driving into the treasure opens it and gives you coins, and a new one appears somewhere else. Smash things on the way for mayhem points, shown at the top right.

The bar at the bottom left is your car's health. It refills slowly when you stay out of trouble. A badly beaten car smokes, and the screen edges flash red on a hard hit. If the car is wrecked you are back on the road in a few seconds.

If a treasure ever lands somewhere you cannot reach, open the menu and choose Skip This Treasure.

## Controls

| Action | Handheld | Keyboard |
|--|--|--|
| Steer | D-pad or stick | Left and Right, or A and D |
| Gas | A | Up or W |
| Brake and reverse | B | Down or S |
| Rocket | X | Space |
| Change view | Y | V |
| Handbrake | L1 | Shift |
| Cruise | L2 | Caps Lock |
| Camera nearer and farther | R2 and R1 | Minus and Equals |
| Map | Select | Tab |
| Menu | Start | Esc |
| HUD on or off | Menu | H |
| Fly or land | L1 and R1 together | F |
| Quit | Menu and Start together | Alt F4 |

Change View steps through hood, bumper and five chase distances. The shoulder buttons are set so the left hand can work them all while the right hand drives. The HUD can also be turned on and off on the Graphics page.

Every button and key can be changed on the Controls page, in the garage or the menu. Choose a row and press the new button or key. Learn Buttons asks for each action in turn: press the button you want, or the current one to keep it. Esc or Menu cancels and puts every button back, Backspace goes back a step. Reset to Defaults restores everything.

## Flying

Press L1 and R1 together, or F, and the car lifts off and hovers. D-pad Up and Down tip the nose to go forward and back. Left and Right roll the car, which slides it sideways and banks it into a turn. Hovering still, they turn it on the spot like on the ground, rolling the same way. Gas climbs and Brake sinks. Let go of everything and it levels out and hovers. You can land on flat roofs and drive around up there. Press the same buttons again to land, or choose Land (Stop Flying) in the menu, which also gets you out of a saucer.

Cities sometimes have a parking garage with two to four open decks. The ramps run up one long side, so drive up, loop round each deck and keep climbing to the top.

## Saucers

Now and then a saucer wakes up and chases you. Outrun it, or let it beam you up and carry you over the land. It carries you about 30 m up. While carried, steer to turn and use D-pad Up and Down to look up and down. Look far down and hold Down to drag the saucer toward the land, let go and it drifts back up. Rockets fire where you point, as many as you like. Press Handbrake to break free and drop, or Fly to break free and fly off. A rocket hit brings a saucer down for a big score.

## Settings

The Graphics page sets Draw Distance, Detail, Auto Quality (eases off when frames run late), Smooth Edges, HUD, the Frame Meter, Neon Text, Glass HUD and Art Texture. Art Texture puts patterns on everything: Fabric (the default) is woven, quilted, dotted, striped, tartan, honeycomb, wavy, starry, hearts, rainbow, tie-dye and sometimes wild cloth with satin, sequin and patent shine, Realistic is asphalt, grass, brick, bark, glass and paint, and None is plain flat color. Sky and Weather sets time of day, weather and the night look. World sets how hilly, curvy and busy the land is. Settings are saved on the handheld, or in your browser on the web.

## Install on a Handheld

1. Download https://woz.lol/groderoad/groderoad.zip (always the newest build) and unzip it, or take `port/Grode Road.sh` and the `port/groderoad` folder from this repo.
2. Copy `Grode Road.sh` and the `groderoad` folder into the ports folder on your handheld's games card: `roms/ports` on Knulli, Batocera, ROCKNIX and AmberELEC, `ports` on the EASYROMS card on ArkOS.
3. Refresh the game list, or restart the handheld.
4. Start Grode Road from Ports.

To update, copy the new files over the old ones. Settings stay.

The included build runs on aarch64 Linux handhelds with PortMaster style ports. It is tested on an Anbernic RG35XX SP running Knulli, at 640x480 and 60 frames a second.

## Build From Source

| Target | Command | Output |
|--|--|--|
| Linux handhelds (aarch64) | `sh build.sh sp` | `port/groderoad/groderoad.aarch64` |
| Web (Emscripten) | `sh build.sh web` | `build/web`, copied to `docs` for GitHub Pages |
| Mac test build | `sh build.sh mac` | `build/groderoad.mac` |

The handheld build uses zig to target glibc 2.28, with Debian's SDL2 headers and aarch64 libraries in `sdk/deb` and `sdk/sdlib`. The web build needs Emscripten. The Mac build needs SDL2 from Homebrew.
