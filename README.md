# Predictive Input Buffer

A Geometry Dash mod that helps with slightly early inputs. It compares your immediate trajectory with a few short delays and can postpone a press or release if the simulation predicts better survival.

| Requirement | Version |
| --- | --- |
| Geometry Dash | 2.2091 |
| Geode | 6.0.0 |
| Platform | Windows x64 |

## Controls

Press **F6** during a level to cycle through the buffer stages.

| Stage | Max delay | Max delay in wave |
| --- | ---: | ---: |
| 1 (default) | 2 ticks | 2 ticks |
| 2 | 4 ticks | 4 ticks |
| 3 | 8 ticks | 8 ticks |
| 4 | 16 ticks | 8 ticks |
| Off | 0 ticks | 0 ticks |

Release buffering applies to wave and robot. Ship bypasses the buffer. The console logs the selected stage and delayed inputs.

## Build with GitHub Actions

1. Push the project files to the repository root, including `.github/workflows/build.yml`.
2. Open **Actions** and choose **Build Predictive Input Buffer**. The workflow runs on push. You can also select **Run workflow** once the workflow is on the default branch.
3. Open a successful run and download **predictive-input-buffer-win64** from **Artifacts**.

## Install

Close Geometry Dash, extract `ai.predictivebuffer.geode` from the artifact ZIP, and place it in `Geometry Dash/geode/mods`. Launch the game and look for **Predictive Input Buffer** in Geode.

## Credits

- **lilWC** - Original mod
- **@n1tr0rmx_** (Discord) - Port to Geometry Dash 2.2091 and Geode 6.0.0
