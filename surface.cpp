#include <life/surface.h>
#include <life/plantae_optics.h>
#include <graph.h>
#include <stdexcept>
#include <utility>

namespace life::surface {
namespace {
static_assert(plantae::herbRevision == 1 && life::morphologyRevision == 2);

bool flowers(int revision) {
    if (revision == life::morphologyRevision) return false;
    if (revision == morphologyRevision) return true;
    throw std::invalid_argument("Unsupported surface morphology revision");
}

template<Pieces pieces>
Geometry herbGeometry(const std::string& id, unsigned) {
    auto plant = plantae::floweringHerb(id,.8);
    if constexpr (pieces == Pieces::Include) {
        const auto summary = plantae::summarizeRibbons(plant,3);
        for (const auto& element : summary.elements)
            plant.geometry.pieces.push_back({element.firstTriangle,element.triangleCount});
    }
    return std::move(plant.geometry);
}

Shape herb(const std::string& id, Pieces pieces) {
    const auto generate = pieces == Pieces::Include ? herbGeometry<Pieces::Include> : herbGeometry<Pieces::Omit>;
    return {{id,0,generate,true,.6f},"flowering-herb"};
}

} // namespace

// An illustrative habit at supported stature, independent of camera,
// neighbours and visit order. It makes no inference about flowering date.
std::optional<FloweringDecision> floweringDecision(const Entity& e, int revision) {
    if (!flowers(revision) || e.form!=Form::Tuft || e.stratum!=Stratum::Ground || !e.parentId.empty() ||
        e.id.empty() || !(e.heightM>=.15 && e.heightM<=1.6)) return std::nullopt;
    const auto lineage = graph::keyed(graph::keyed(1,"life.flowering-habit"),e.lineageId);
    // Vary the fraction between lineages. Keep the ordinary form dominant.
    return FloweringDecision{unsigned(graph::keyed(lineage,e.id)%FloweringDecision::bins), unsigned(2 + lineage%7)};
}

std::vector<Shape> palette(const Lineage& l,int revision,Pieces pieces) {
    std::vector<Shape> result;
    for (const auto& p : prototypesOf(l)) result.push_back({p,{}});
    if (flowers(revision) && l.form==Form::Tuft && l.stratum==Stratum::Ground)
        result.push_back(herb(l.id,pieces));
    return result;
}

std::optional<Shape> select(const Entity& e,int revision,Pieces pieces) {
    if (auto habit=floweringDecision(e,revision); habit && habit->passes()) return herb(e.lineageId,pieces);
    if (auto p=prototypeOf(e)) return Shape{*p,{}};
    return std::nullopt;
}
} // namespace life::surface
