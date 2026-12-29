#pragma once
#include <life/morphology.h>
#include <string_view>

namespace life::surface {

// A surface can add representations of the same lineage without adding
// species or changing the local population. Empty detail is the base mesh.
inline constexpr int morphologyRevision = 3;
struct Shape : Prototype {
    std::string_view detail;
    std::string modelKey() const {
        return detail.empty() ? lineageId : lineageId + "/" + std::string(detail);
    }
};
std::vector<Shape> palette(const Lineage&, int revision = morphologyRevision);
std::optional<Shape> select(const Entity&, int revision = morphologyRevision);

} // namespace life::surface
