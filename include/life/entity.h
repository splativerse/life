#pragma once
#include <life/community.h>
#include <unordered_map>

namespace life {

// One established root in the patch axes. A shoot names its primary
// parent by stable ID. Primary entities leave parentId empty.
struct Entity {
    std::string id, lineageId, parentId;
    Form form;
    Stratum stratum;
    double eastM, northM, turnDeg, heightM;
    bool dense;
};

class Population {
public:
    const graph::Point origin;
    const std::string poolId;
    Population(graph::Point origin, std::string poolId, std::vector<Entity> entities);
    const std::vector<Entity>& entities() const { return roots; }
    const Entity* find(const std::string& id) const;
private:
    const std::vector<Entity> roots;
    const std::unordered_map<std::string, std::size_t> byId;
};

// Bind one resolved patch. Only a request at its original sample point
// and host can read the count and the Population in value.whole.
void registerPopulation(graph::Providers&, graph::Kinds, std::shared_ptr<const Population>);

} // namespace life
