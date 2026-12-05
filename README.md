# Predictive Input Buffer

This Geometry Dash mod helps when you press or let go a little too early. It checks what would happen if your input came a bit later. If waiting could help you avoid a crash, it delays that input.

| Requirement | Version |
| --- | --- |
| Geometry Dash | 2.2091 |
| Geode | 6.0.0 |
| Platform | Windows x64 |

## Controls

Press **F6** while playing to switch between four buffer stages and **Off**. A higher stage lets the mod wait longer before sending an input.

| Stage | Max delay | Max delay in wave |
| --- | ---: | ---: |
| 1 (default) | 2 ticks | 2 ticks |
| 2 | 4 ticks | 4 ticks |
| 3 | 8 ticks | 8 ticks |
| 4 | 16 ticks | 8 ticks |
| Off | 0 ticks | 0 ticks |

In wave and robot, the mod can also delay when you let go. The buffer turns off in ship mode. The console shows your current stage and tells you when an input was delayed.

## Build with GitHub Actions

1. Push the project files to the main folder of your GitHub repo. Include `.github/workflows/build.yml`.
2. Open **Actions → Build Predictive Input Buffer**. The build starts when you push. You can also click **Run workflow** after the workflow file is on the default branch.
3. When the build finishes successfully, open it and download **predictive-input-buffer-win64** under **Artifacts**.

## Install

1. Close Geometry Dash.
2. Open the downloaded ZIP and extract `ai.predictivebuffer.geode`.
3. Move the `.geode` file to `Geometry Dash/geode/mods`.
4. Open the game and look for **Predictive Input Buffer** in the Geode mod list.

## Need help?

Enter the discord by clicking this link:
[Discord Server](https://discord.gg/yNrWyDvEkW )

## Credits

- **lilWC** — Created the original mod.
- **@n1tr0rmx_** (Discord) — Updated it for Geometry Dash 2.2091 and Geode 6.0.0.
