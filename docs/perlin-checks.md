# Perlin JSON UI measurements

The baseline is the supplied jsonui-main (21) source. The native Linux build used GCC 14 Release, the pinned dependencies, and the project's Unifont 15.1.01 fallback. Tests used the supplied loose UI directory and selected server overlays. No game files are included.

The public frame now reuses its existing string and property storage. Snapshots of keyed rows and factory items only trigger evaluation when the data changes or a local edit needs acknowledgement. Binding records reset in place so retained controls can safely refer to them. Inheritance avoids copying a definition until it actually gains a property. The parser rejects invalid UTF-16 surrogate escapes.

Selected vanilla manual and settings sections and CubeCraft shop layouts now keep the selector active and compile the contents on demand. This moves some work to first selection. It can also delay diagnostics and texture discovery until the section opens. The optimization requires a matching template and binding shape. Unrecognized pack structures follow the existing path.

## Reproducing the checks

Use a base directory containing ui/ and the highest-priority overlay directory containing ui/. The tested CubeCraft directory starts with 4f36c351 and ends in 15976044. The Hive directory starts with 122b7cd2 and ends in 11691742. The server extraction used UI JSON, manifests and paths matching */ui/* including UI textures. The vanilla upload lacks the full game texture library.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
build/jsonui-sweep "$BASE"
build/jsonui-sweep "$BASE" "$CUBECRAFT"
build/jsonui-sweep "$BASE" "$HIVE"
build/jsonui-shopbench "$CUBECRAFT" "$BASE"
```

The CSV reports per-case wall-clock medians in milliseconds over three sweeps per build. It separates the first creation and layout, an update at 1/60 second, and repeated calls with unchanged inputs. It excludes pack loading and raster time from those timings. The EggWars rows use nine runs of the separate 600-slot fixture. Its initial timer includes synthetic slot generation and the final row returns to tab zero. Timing varies with machine load. Compare like rows and avoid treating an idle cache hit as the cost of opening a screen.

The sweep renders at 1280 by 720 with a 640 by 360 GUI viewport. Control counts, draw counts and software pixel hashes compare the two library builds. Some screens depend on missing host data or textures and can be blank. Matching hashes do not establish visual parity with Bedrock. The Windows binary and PDB identifiers matched, but no native game frames were captured. The Perlin client, GPU path, live server traffic and mobile input were outside this standalone build.

## Results

All 25 native tests passed. All 323 sweep cases and 10 EggWars steps retained the baseline control and draw counts and software pixel hashes. Fifteen settings cases reported four fewer unresolved variables each while their sections remained uncompiled. A separate synthetic check alternated eight populated slot configurations in each of two shops. Both builds produced matching fingerprints of visible paths, text, property bags, properties, bounds and opacity for all 16 states. Heavy populated transitions still exceeded 100 ms in some runs.

| Workload | Original ms | Updated ms |
| --- | ---: | ---: |
| Vanilla first layout, median of 196 cases | 4.876 | 4.541 |
| Vanilla update | 0.464 | 0.394 |
| CubeCraft first layout, median of 115 cases | 12.896 | 10.899 |
| CubeCraft update | 1.783 | 1.252 |
| Hive first layout, median of 12 cases | 4.991 | 3.174 |
| Hive update | 0.512 | 0.285 |
| Winter shop, no inventory data, first layout | 273.918 | 12.996 |
| EggWars, populated, initial open | 69.091 | 64.760 |
| EggWars, median across nine tab changes | 37.319 | 33.810 |

The timings include individual regressions. The aggregate results describe these fixtures on a shared Linux host. They cannot predict in-game FPS.

Of 323 routes, 139 had higher median first-layout wall time and 94 had higher median update time. The largest first-layout increases occurred in the dressing room color picker, expanded appearance and inventory. In a separate 12-open check measuring process CPU time after pack loading, their medians in milliseconds were 39.85 to 39.77, 39.04 to 39.50, and 19.01 to 18.69 respectively. Wall-clock variation was much larger. Performance on those screens remains uncertain.
