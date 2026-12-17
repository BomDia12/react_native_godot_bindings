# Godot-owned game UI

The game has three enemies and a 100-item inventory written in GDScript. Each enemy
owns a React Native surface, and so do the inventory and the HUD; all five share one
runtime and bundle. Godot signals update React directly.

From the binding repository:

```sh
GODOT_EDITOR="${GODOT_SOURCE_DIR:-$PWD/godot}/bin/godot.linuxbsd.editor.dev.x86_64.react_native"
npm --prefix samples/game-ui ci
GODOT_EDITOR="$GODOT_EDITOR" npm --prefix samples/game-ui run build:godot
"$GODOT_EDITOR" --editor --path samples/game-ui --import
"$GODOT_EDITOR" --path samples/game-ui
```

Press **1**, **2** or **3** to damage that enemy and **P** to pick up a potion. Click an
inventory row to use the item.

The column on the right is the HUD. It shows party health from Godot messages, a minimap
camera on the live world and sprite-framed slots you drag items between. Its settings
change the volume, the language and the potion key, and restore them on the next start.

The `.tres` and GDScript binding schemas in `game/` are project code; no game rules are
compiled into the engine. `scripts/stage_game_demo.py` copies the built game, without its
Node dependencies, to a standalone Godot project (`../godotProjects/Phase6BGame` by default).
