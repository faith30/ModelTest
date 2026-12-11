#!/bin/sh
UE_TRUE_SCRIPT_NAME=$(echo \"$0\" | xargs readlink -f)
UE_PROJECT_ROOT=$(dirname "$UE_TRUE_SCRIPT_NAME")
chmod +x "$UE_PROJECT_ROOT/Lyra/Binaries/Linux/LyraServer"
"$UE_PROJECT_ROOT/Lyra/Binaries/Linux/LyraServer" Lyra "$@" 
