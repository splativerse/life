# Plantae · reconstructing the plant generator in Life

**Design record · 28 December 2026.** Plantae is the proposed plant module in the Life repository. These files preserve the behavior of the Three.js study before the native port. The standard launcher still uses Life's [existing community and morphology providers](../README.md). The reference viewer and JavaScript runtime are optional development tools.

## Start with a flowering meadow

Use [catalog.json](catalog.json) to build an input vector. Copy all defaults, apply the chosen study's overrides, then apply any explicit edits. Keep the seed with the individual. For **Meadow blooms** at seed 1729 the four primaries support nine lateral shoots, 151 blades and nine flower sites. The full mesh has 9,931 triangles. Changing reproduction to Berries should leave the same supporting shoots and bud positions. Rotating the camera should change none of these values.

Use [recipe.py](recipe.py) from the Life checkout with Python 3.9 or later. It exports v1 JSON for the original viewer or a future native reader. The examples recover a specimen, vary the reproductive display, then create a sweep. The exporter only reconstructs inputs. It does not draw the resulting plants.

```sh
python3 plantae/recipe.py --check
python3 plantae/recipe.py 'Meadow blooms' > meadow.json
python3 plantae/recipe.py 'Meadow blooms' --seed 0 --patch '{"reproduction":"Berries"}' > berries.json
python3 plantae/recipe.py 'Meadow blooms' -n 4 > flower-array.json
python3 plantae/recipe.py 'Growth forms' -n 8 --axes habit forks > crowns.json
```

The independent layout check covers 2,582 populated cells. It compares the ordered coordinates and swept values against the captured JavaScript output.

[Growth rules](growth.md) describe the generator. [Reference cases](#acceptance-data) capture observable outputs. A study names a starting recipe and a set of axes. A new plant can combine any valid settings. Adding a new study should require no renderer change.

## Module boundary

```mermaid
flowchart LR
    Host["Host frame and epoch"] --> Site["Sampled site"]
    Host --> Pool["Lineage pool"]
    Site --> Root["Established individual"]
    Root -->|expresses| Traits["Lineage traits"]
    Pool --> Traits
    Root --> Growth["Plantae growth snapshot"]
    Traits --> Growth
    Site --> Growth
    Growth --> Mesh["Close geometry"]
    Growth --> Parts["Shoots, leaves and organ groups"]
    Growth --> Shed["Detached material and stock"]
    Parts --> Fits["Fitted splats and coarser groups"]
    Mesh --> Ray
    Fits --> Ray
    Shed --> Floor["Surface provider"]
```

- **Latentverse** supplies containment, typed references, observations and requirements. The laboratory module used a host containing sites and lineages, with each individual under a site and a typed reference to a lineage. The [graph exercise](https://github.com/splativerse/splativerse/issues/40#issuecomment-8172849957) reproduced growth for 23 studies, 325 one-axis samples and nine stand members. It used explicit inputs and the reference generator. No plant vocabulary was added to the core.
- **Life** resolves establishment, the shared local lineage pool, feasible growth stages and root placement. Plantae expresses the chosen genotype under local conditions. Keep [population identities](../SURFACE-LIFE.md) separate from morphology and rendering revisions. A world may support many lineages with local dominance. A named example must never establish life on its own.
- **Hosts** can be habitats, planetary surfaces or authored scenes. Resolve environmental values at a defined time and footprint, with source, units and validity. A missing measurement stays unknown. Air pressure, photon flux, local spectrum and immersion need independent evidence. An established root with unavailable morphology retains its identity and reports the missing capability.
- **Ray** consumes root-relative geometry, material properties, bounds, optical summaries and optional motion. Its scheduler can evict detail independently of the population. Navigator and command tools can inspect recipes, sample sweeps and report causes without becoming alternate generators.

## What the graph must carry

The [catalog](catalog.json) records all 24 fields with their source names, limits, defaults, enumeration order and logarithmic flags. It includes the four illustrative spectra and pigment responses. These are reference controls for a water-dependent model, with no claim of biological calibration. Use explicit adapters between the host and this versioned vocabulary.

| Scope | Controls | Meaning |
|---|---|---|
| Host and epoch | tilt, orbit | Degrees. Orbit is the seasonal phase, measured from the northward equinox. |
| Local site | latitude, wetness, temp, soil | Degrees, water regime from arid through immersed, growing-season °C and substrate. Wetness above 75 also affects buoyancy. |
| Local medium | pressure, oxygen, co2 | kPa, volume percent and ppm. |
| Local light | light, spectrum | Photon flux in µmol/m²/s and the filtered 400–750 nm mix at the organism. Power alone cannot recover the spectrum. |
| Lineage architecture | stature, habit, forks, spread, support | Potential axis length in metres, dominance, branching, angular spread and rigidity. |
| Lineage tissue and development | blade, storage, extension, reproduction, pigment | Blade width, stem storage, growth habit, reproductive display and pigment response. |
| Lineage response | deciduous, retention | Leaf loss propensity and dead lateral branch retention in percent. |
| Individual | dieback | Damage in percent. A dormant individual can recover at the next season. Death is a separate condition. |

Also carry an unsigned 32-bit reference seed including zero, an attachment frame and position, generator revision, and current and historical site transmission and water adjustment. Each placement in a stand has its own seed and local X/Z offset. The original solo recipe assumes unobstructed light and zero local water adjustment. These defaults describe the controlled experiment.

Native integration must respect Life's water transport, gravity, wind and growth-stage limits. Keep the reference replay path measurable separately from applying those extra constraints. Do not silently clamp a requested world to the atlas range. Expose unsupported inputs and record the rule that limited growth.

## Range of forms

| Use these studies | Check for |
|---|---|
| Growth forms · Dominance × branching | A continuous range from several low leaders to a narrow, strongly dominant crown |
| Seasons & tilt · Dieback & retention · Dormant or dead | Opposite seasons, reversibility, standing dead wood, detached branches |
| Alien suns · Atmospheres · Climate bands | Pigment overlap, partial pressures, temperature and water availability |
| Lichen mat · Prairie grass · Desert rosette | Small ground forms, narrow blades and radial leaves |
| Columnar cactus · Barrel cactus · Grandidier’s baobab · Madagascar octopus tree | Ribbing, spines, swollen trunks, taper and crown position |
| Meadow blooms · Fruit & nuts | Petals, stamens, berries and capped nuts on stable sites |
| Twining vine · Rhizome colony | Helical stems, below-ground connectors and above-ground runners |
| Rainforest canopy · Giant sequoia · Coastal conifers | Tall branching envelopes and terminal foliage sprays |
| Kelp bed | Flexible submerged tissue, altered blade curvature and suppressed woody growth |

Every entry has an exact base recipe and ordered axes. Names describe the reference's visual studies. They do not assert taxonomy or biological feasibility. The controls allow crossovers such as a flowering runner. There is no need for one C++ class per preset.

## Reconstruct the sweep tool

Version 1 has two input forms. A specimen has `seed`, `parameters` and optional `settings`. An array has `seed`, `base`, ordered `axes`, resolution `n` and derived `rows`. Apply the six condition defaults to old recipes missing those fields. Validate all other inputs. Restore from the base and axes, then recompute the rows. Inspecting a base specimen uses its values exactly. A sweep replaces only the selected coordinates. Each cell keeps the same seed. Taking a cell as a new base makes its full parameter vector available for the next experiment.

| Distinct axes | Numeric resolutions | With choices |
|---|---|---|
| 2 | 2, 3, 4, 6, 8 | 2, 3, 4 |
| 3 | 2, 3, 4, 5, 6 | 2, 3, 4 |
| 6 | 2, 3 | 2, 3 |
| 8 | 2 | 2 |

For coordinate i, use t = i/(n−1). Interpolate linear ranges directly and logarithmic ranges as min × (max/min)^t. Stature uses three significant digits. Other sampled scalars round to the nearest integer, with ties toward positive infinity. Sample choices at round(t × (count−1)). Orbit alone uses round(360 × i/n), avoiding a duplicate full turn. Base controls can retain fractional values.

The first two axes are column and row. For three axes wrap the third axis into tiles with ceil(√n) tiles across. Leave unused cells null. For six and eight axes, even-numbered coordinates starting at zero are base-n column digits, odd ones are row digits, least significant first. Traverse tiles by row then column and cells within each tile by row then column. **Fit each** and **True scale** affect viewing only. Blade visibility, camera rotation and file export must leave the growth records untouched.

## Acceptance data

All JSON Lines files have one case per line. Start with the exact discrete outputs. For numeric comparisons report absolute and relative errors, allowing for the numeric precision of the port. The captured values are reference observations, independent of GPU pixel output.

| File | Coverage |
|---|---|
| [specimens.jsonl](specimens.jsonl) | 87 specimens, including the 23 bases, all 16 extension × reproduction pairs, seed endpoints, five petal counts, season, damage and spectrum controls. Apply each patch after the study overrides. Orders count surviving axes at depths 0–3. The first blade tuple contains parent, node, length, half width, bend and twist. Full and preview maps give triangle counts by nonempty material group. |
| [arrays.jsonl](arrays.jsonl) | 26 layouts including 6D, 8D and an incomplete last tile row. Each digest hashes compact UTF-8 JSON of [row, column, swept values…] tuples in traversal order with JavaScript number formatting. |
| [communities.jsonl](communities.jsonl) | 12 stands of nine plants. Compare seeds, local placements, historical and current resources and resulting counts. |
| [debris.jsonl](debris.jsonl) | 15 cases covering short and prolonged accumulation, burial without decay, and persistent wood. Compare the actual stock separately from the bounded sample. |

With a separate checkout of the reference program and its dependencies installed, run `node plantae/capture.mjs "$PLANTAE_SOURCE"` from Life. This checks the recorded files byte for byte using the original JavaScript implementation. The catalog pins source fingerprints and Three.js 0.180.0. Use `--write` only to capture an intentionally revised baseline. Review the diff. No Node installation is needed for normal Life builds.

## Port in this order

1. Load complete explicit recipes in a standalone Life test. Reproduce seasonal response, deterministic birth order and attachment landmarks. Expose the resolved inputs through a separately selectable provider.
2. Reproduce close geometry, material groups, neighbor competition and the detritus balance. Preserve the existing world, lineage and root IDs. Never let viewing distance or geometry limits change seed consumption.
3. Supply optical groups from the same snapshot. The [Meadow blooms experiment](https://github.com/splativerse/splativerse/issues/40#issuecomment-8172849957) used 151 fitted blades, 162 analytic stem segments and 90 flower pieces. The 403 records grouped into 35 shoot, 12 main-stem or three whole-plant summaries by material. Only the blade fits used a learned model. Retain children or regenerate from the recipe. Coarse summaries alone cannot recover the plant.
4. Compare the same approach, pause, retreat and restart on sparse and dense ground through the ordinary launcher. Measure silhouette, gaps, moving shade, frame time and memory. Resolve the beaded stems and premature gap closure before choosing projected thresholds. Check leafless plants independently. No neural model is required to reproduce a specimen.
