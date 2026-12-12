#!/bin/bash
# Grode Road: low poly driving and destruction in a world made as you drive.
XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
else
  controlfolder="/roms/ports/PortMaster"
fi
if [ -f "$controlfolder/control.txt" ]; then
  source "$controlfolder/control.txt"
  [ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
  get_controls
  export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
fi
GAMEDIR="$(cd "$(dirname "$0")/groderoad" && pwd)"
cd "$GAMEDIR" || exit 1
> "$GAMEDIR/log.txt" && exec > >(tee "$GAMEDIR/log.txt") 2>&1
export GR_HOME="$GAMEDIR"
ARCH="${DEVICE_ARCH:-aarch64}"
if [ -n "$GPTOKEYB" ]; then
  $GPTOKEYB "groderoad.$ARCH" &
  pm_platform_helper "$GAMEDIR/groderoad.$ARCH"
fi
./groderoad.$ARCH
if [ -n "$GPTOKEYB" ]; then
  pm_finish
fi
