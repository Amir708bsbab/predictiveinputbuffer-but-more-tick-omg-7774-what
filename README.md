# Predictive Input Buffer

A Geometry Dash mod that helps with slightly early inputs. It simulates your trajectory and can briefly delay a press or release if the simulation predicts that the delay will help you avoid a crash.

| Requirement | Version |
| --- | --- |
| Geometry Dash | 2.2091 |
| Geode | 6.0.0 |
| Platform | Windows x64 |

## Controls

Press **F6** while playing a level to cycle through the buffer settings.

| Setting | Max delay | Max delay in wave |
| --- | ---: | ---: |
| Stage 1 (default) | 2 ticks | 2 ticks |
| Stage 2 | 4 ticks | 4 ticks |
| Stage 3 | 8 ticks | 8 ticks |
| Stage 4 | 16 ticks | 8 ticks |
| Off | 0 ticks | 0 ticks |

The mod can buffer releases in wave and robot mode. Ship mode bypasses the buffer. The console shows the selected stage and logs when the mod delays an input.

## Build with GitHub Actions

1. Push the project files to the root of your repository, including `.github/workflows/build.yml`.
2. Open **Actions → Build Predictive Input Buffer**. The workflow runs on push. You can also start it manually with **Run workflow** once the workflow file is on the default branch.
3. Open a successful run and download **predictive-input-buffer-win64** from **Artifacts**.
4. Extract `ai.predictivebuffer.geode` from the downloaded ZIP.

## Install

1. Close Geometry Dash.
2. Place `ai.predictivebuffer.geode` in `Geometry Dash\geode\mods`.
3. Launch the game and check that **Predictive Input Buffer** appears in the Geode mods list.

## Credits

- **lilWC** · Original Predictive Input Buffer
- **@n1tr0rmx_** (Discord) · Port to Geometry Dash 2.2091 and Geode 6.0.0
