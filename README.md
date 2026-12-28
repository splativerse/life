# Life

Life is the home for [Splativerse](https://github.com/splativerse/splativerse) modules that describe what lives where and how local conditions shape it. The name is provisional. There are no runnable modules here yet.

## First migration

The first goal is to move the existing trees, shrubs and grass behind module contracts while preserving their appearance in [Ray](https://github.com/splativerse/ray). At a fixed seed, position and time, compare the same stand of trees before and after the move. Check its distribution, scale, silhouettes and shadows.

## What a module needs

A vegetation module could ask for light, temperature, water and effective gravity at a site. [Bodies](https://github.com/splativerse/bodies) might supply those properties on a planet. A habitat could supply them in its own local frame. Either way, the module should explain which inputs let a species grow there.

An unavailable water measurement and a measured dry site have different meanings. Preserve that distinction when [Latentverse](https://github.com/splativerse/latentverse) evaluates a rule. A graph inspector should be able to explain the result without opening a rendering window.

## What other modules can use

Modules in this repository can register independently. A world can have vegetation without animals or builders. A [Structures](https://github.com/splativerse/structures) generator that needs evidence of builders must ask for that specific property. The presence of trees alone tells it nothing about who could have built a settlement.

See the [integration roadmap](https://github.com/splativerse/splativerse/blob/main/docs/reference/integration-roadmap.md) for the example profiles.

## Proposed surface modules

[Life at a sampled site](SURFACE-LIFE.md) describes the first water-dependent modules, how habitat suitability differs from occupancy, and how to test plant form against transport and wind loads.
