# Life

Life supplies optional [Splativerse](https://github.com/splativerse/splativerse) modules for living things. The first provider estimates ground and canopy cover for rooted, water-dependent vegetation. It works on a habitat with no planet, display or graphics device.

## Try a site

Check out [Latentverse](https://github.com/splativerse/latentverse) beside Life, or pass its checkout with `-DLATENTVERSE=...`. Use CMake and a C++20 compiler.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
build/life_probe --schema
build/life_probe garden 1 42 0 0 0 0 4 2 established 294 .65 180 .8
```

The probe takes `WORLD REVISION SEED X_M Y_M Z_M SECONDS RADIUS_M RESOLUTION_M OCCUPANCY TEMP_K MOISTURE LIGHT_WM2 ROOTING`. The example uses a four-metre radius and a two-metre filter width. It reports about 68% ground cover and 40% canopy cover. The two layers can overlap. Change `garden` to `second` for another pool with the same conditions. Try `sterile` or `unknown` in place of `established`, or quote `'?'` in place of a measurement.

These are explicit habitat inputs. The example supplies occupancy. It makes no prediction of whether life originated on a planet.

## Bind a host

Link the CMake target `life_community` and include [life/community.h](include/life/community.h). Generate a pool once per canonical world key, generation revision and seed. A stable key includes the reality and the world's identity within it. Avoid display labels, local ordinals reused between systems, map coordinates and sample order. A habitat can instead supply its own named pool with stable, distinct lineage IDs.

```cpp
const auto pool = life::Pool::generate(worldKey, revision, seed);
const auto result = life::sample(pool, point, site);
```

For graph queries call `life::registerCommunity(providers, kinds, poolAt, siteAt)` with the applicable kind mask and two callbacks on a Latentverse sample and target. Both callbacks are required. A missing pool at an individual site is allowed. Resolve the position into the target's stable local frame first. The sample retains the reality, revision, frame, local metres, epoch seconds, radius and requested spatial resolution. The callbacks share one immutable query and the results are cached only within it.

| Graph provider | Output |
| --- | --- |
| `life.pool` | Candidate pool identity, independent of whether the site is occupied |
| `life.cover` | Projected fractions [ground, canopy] in [0, 1] |
| `life.ground-dominant`, `life.canopy-dominant` | Lineage with the largest fraction in that stratum, inapplicable for an empty layer |

The [probe](probe.cpp) shows registration and extraction of the full `Community` from the successful cover observation. This includes sorted subordinate members, exclusions, the original site observations and their validity. Leave Life unregistered and the graph reports a missing provider. Explicit sterility gives zero cover even without a pool. Unknown occupancy stays unknown. A site on an inhabited world can still be bare. A missing condition propagates its status, and an out-of-range measurement is unsupported.

### What to supply

Provide the source and the following fields on the same physical footprint. Use growing-season means applicable at the query epoch. A passing shadow or sunset has no immediate effect on abundance.

| Site field | Meaning |
| --- | --- |
| `temperatureK` | Mean near-surface growing temperature in kelvin |
| `moisture` | Mean accessible liquid water as a fraction of local capacity, 0 dry to 1 full |
| `lightWm2` | Mean incident surface irradiance in W/m², including night |
| `rooting` | Fraction of the footprint with substrate that roots can penetrate |
| `resolutionM` | Physical width of the supplied environmental filter in metres, if known |

Supply measured or modeled environmental fields directly. Display colors and climate class names cannot establish any of these values. Cover records the coarsest known filter width among the request, site and individual inputs. The footprint radius stays independent. Supply actual input support when known. Numerical uncertainty remains unspecified because the model is uncalibrated.

### Model limits

Revision 1 uses twelve potential lineages with inherited environmental preferences, growth form and potential height. A continuous 25 km field approximates regional prevalence and dispersal limits. Finer patches at 8 m for herbs and 64 m for trees modulate abundance. Large footprints attenuate these variations toward their mean using the larger of the footprint diameter and filter width. This is an approximation, with no explicit dispersal history or integration over heterogeneous terrain. Fitness combines temperature and moisture tolerance with saturating light response. Relative weights divide available rooting area within each layer, leaving some bare ground.

This increment describes communities. It does not place individuals, replace Ray's existing vegetation, or use a maximum lineage height as a prediction of achieved height. Before migrating the existing stands, compare distribution, silhouettes, shadows, local lighting and tracing cost at the same seed, time and location.

[Life at a sampled site](SURFACE-LIFE.md) describes the wider design. Keep later modules independent. A [Structures](https://github.com/splativerse/structures) generator requiring builders needs evidence of builders, even at a densely forested site.
