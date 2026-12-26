# Board pack CI

[简体中文](CI_ZH.md) · [Home](../README.md)

## Build contract

[The workflow](https://github.com/waveshareteam/waveshare_boards/blob/main/.github/workflows/ci.yml)
discovers first-party board definitions and builds `ci/test_app` for each selected
board. It does not scan upstream board packs or publish firmware artifacts.

The [version file](../ci/versions.json) pins one stable ESP-IDF release for all profiles.
Each run queries the registry for the oldest and newest stable Board Manager releases
allowed by the manifest, with a minimum of **0.7.5**. Identical versions run once.
A failed registry query, generation step or build fails the checks.

Each Board Manager version covers 39 profiles across C5 (1), C6 (3), S3 (13),
P4 (19) and S31 (3). ESP-IDF [lists S31 as supported in v6.1.1](https://github.com/espressif/esp-idf/blob/v6.1.1/tools/idf_py_actions/constants.py).
The [LCD-7C and LCD-7D](BOARDS.md#s31-touch-lcd-7c-and-7d) profiles build separately.
CI does not exercise their CH32V003 control sequences or physical hardware.
All targets use the same pins for ESP-IDF, Component Manager and esp-bmgr-assist.

Board Manager 0.7.5 recognizes `waveshare_boards` in managed installs, local
`components/` clones, and manifest `override_path` dependencies. The integration
test uses the override form and invokes discovery without `-c`.
Use `boards/<full_model>/` inside the pack: local scanning begins at the
application's `components/` root, so adding another chip directory exceeds its
three-level search limit. See [layout and source evidence](BOARDS.md).

## Automatic ESP-IDF updates

The [update workflow](../.github/workflows/update-idf.yml) checks the upstream
[Espressif releases](https://github.com/espressif/esp-idf/releases) daily at 02:23 UTC
and on manual dispatch on `main` in the upstream repository. It compares numeric
versions, ignores drafts and prereleases, and skips downgrades and duplicate proposals.

Each new candidate runs the full CI matrix. Only after every job passes and `main`
still points to the validated commit can the workflow open a PR changing
`ci/versions.json` on a separate branch. Maintainers review and merge it.
Ordinary builds and publication use the version pinned in the checked-out commit.
A missing image or incompatible dependency fails validation and leaves the pin in place.
Update the tool constraints and repeat validation if needed.

## Change routing

The lightweight metadata, unit-test, navigation, and packaging checks run on every
PR. `Board pack checks` is the stable aggregate status suitable for branch protection.

| Change | Board builds |
| --- | --- |
| Root or nested Markdown, documentation images | None |
| Issue forms, license, ignore rules | None |
| Files inside one board directory | That board |
| Shared headers | Boards that include the header directly or transitively. Unattributed or global inputs select all boards |
| Pack version only | No additional boards |
| CI scripts, tests, workflows, other root manifest changes or CMake | All boards |
| Deleted or renamed paths | Use consumers from both sides of the diff and build the affected boards that still exist |
| Firmware documentation, source, binary, archive | Reported separately; no board build |
| Unrecognized non-documentation input | All boards; path reported for review |
| Empty or unavailable Git diff | Error; no silent fallback |
| Manual or publication validation | All boards |

`ci/scripts/board_pack.py matrix` writes the `matrix` and `has_builds` outputs
consumed by the build job. New commits cancel obsolete PR runs. Publication runs
are serialized and are not cancelled by later PR commits.

`check_docs.py` is a limited check of root/docs bilingual pairs, local navigation
targets, and homepage section symmetry. It does not claim full Markdown ownership,
fragment, language-routing, or private-data auditing. Review those items when
changing public documentation.

## Local reproduction

Clone into `waveshare_boards` and activate the ESP-IDF version pinned in the version file. Run these commands from the repository root.

```bash
python -m pip install PyYAML==6.0.3 idf-component-manager==3.0.3 esp-bmgr-assist==0.8.3
python -m unittest discover -s ci/scripts -p 'test_*.py' -v
python ci/scripts/board_pack.py check
python scripts/update_supported_boards_table.py --check
python ci/scripts/check_docs.py
python ci/scripts/board_pack.py matrix --all
python ci/scripts/board_pack.py pin 0.7.5
idf.py -C ci/test_app bmgr -l
idf.py -C ci/test_app bmgr -b esp32_s3_touch_lcd_7
idf.py -C ci/test_app reconfigure
idf.py -C ci/test_app build
compote component pack --name waveshare_boards
```

Use a fresh checkout for each IDF/Board Manager combination so generated
components, dependency locks, and sdkconfig files do not cross environments.
For an offline matrix reproduction, append `--bmgr 0.7.5` to the matrix command.
For a PR range, use `matrix --base origin/main` with the complete Git history.
The integration manifest pin is temporary build input; do not commit a changed
pin unless intentionally changing the baseline.

## Evidence and boundaries

The [board notes](BOARDS.md) describe the product examples, drivers, revisions
and application prerequisites. CI checks discovery, generation and compilation.
Display, touch, power, audio and network operation require tests on each board.
