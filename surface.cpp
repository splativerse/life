#include <life/surface.h>
#include <life/plantae_geometry.h>
#include <graph.h>
#include <stdexcept>

namespace life::surface {
namespace {
static_assert(plantae::herbRevision == 1 && life::morphologyRevision == 2);

bool flowers(int revision) {
    if (revision == life::morphologyRevision) return false;
    if (revision == morphologyRevision) return true;
    throw std::invalid_argument("Unsupported surface morphology revision");
}

Shape herb(const std::string& id) {
    return {{id,0,[](const std::string& lineage, unsigned) {
        return plantae::floweringHerb(lineage,.8).geometry;
    },true,.6f},"flowering-herb"};
}

// An illustrative habit at supported stature, independent of camera,
// neighbours and visit order. It makes no inference about flowering date.
bool floweringHabit(const Entity& e) {
    if (e.form!=Form::Tuft || e.stratum!=Stratum::Ground || !e.parentId.empty() ||
        e.id.empty() || !(e.heightM>=.15 && e.heightM<=1.6)) return false;
    const auto lineage = graph::keyed(graph::keyed(1,"life.flowering-habit"),e.lineageId);
    // Vary the fraction between lineages. Keep the ordinary form dominant.
    return graph::keyed(lineage,e.id)%64 < 2 + lineage%7;
}
}

std::vector<Shape> palette(const Lineage& l,int revision) {
    std::vector<Shape> result;
    for (const auto& p : prototypesOf(l)) result.push_back({p,{}});
    if (flowers(revision) && l.form==Form::Tuft && l.stratum==Stratum::Ground)
        result.push_back(herb(l.id));
    return result;
}

std::optional<Shape> select(const Entity& e,int revision) {
    if (flowers(revision) && floweringHabit(e)) return herb(e.lineageId);
    if (auto p=prototypeOf(e)) return Shape{*p,{}};
    return std::nullopt;
}
} // namespace life::surface
