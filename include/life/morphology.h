#pragma once
#include <life/entity.h>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace life {

// Local metres, +Y up, with the ground contact at the origin. Triangle
// indices and per-face colour indices are zero-based. Colours are linear RGB.
struct Geometry {
    std::vector<std::array<float,3>> vertices;
    std::vector<std::array<std::uint32_t,3>> triangles;
    std::vector<std::uint8_t> materials;
    std::vector<std::array<float,3>> colors;
    double trunkRadiusM = 0; // positive for a load-bearing stem with solid contact
    double heightM = 0, radiusM = 0; // maximum Y and maximum radial distance in XZ
    std::vector<float> translucency; // optional transmission per palette entry
};

inline constexpr int morphologyRevision = 2;

// Two-sided leaf ribbons. Cache one prototype per lineage, density and
// stature, then scale to the site's supported height about the root.
Geometry tuftGeometry(const std::string& lineageId, bool dense, bool tall);
// Use the ratios in exampleGrowthScenario. Scale about the root to a
// passing growth stage. Variant 0 is short, variants 1 and 2 are tall.
Geometry woodyGeometry(const std::string& lineageId, Form form, unsigned variant);

// A provider can add another growth form without exposing its rules to a
// renderer. Members with the same key share one root-relative geometry.
struct Prototype {
    std::string lineageId;
    unsigned variant;
    Geometry (*generate)(const std::string&, unsigned);
    bool flexible;
    float translucency;
};
std::optional<Prototype> prototypeOf(const Entity&);
std::vector<Prototype> prototypesOf(const Lineage&);

} // namespace life
