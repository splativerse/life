#pragma once
#include <life/stages.h>
#include <cstddef>

namespace life {

struct Placement {
    std::string id; // stable across ordering, budgets and repeat visits
    std::size_t shape; // index into the supplied GrowthReport::shapes only
    double eastM, northM; // along the two local patch axes from cell centre, within [-width/2, width/2)
    double turnDeg; // local patch rotation in [0,360)
};

// One square in a fixed metric grid. Supply a stable world-scoped cell ID.
// An unavailable growth report is an error. A known zero yields no roots.
std::vector<Placement> place(const GrowthReport& growth, const std::string& cellId,
                             double widthM, int canopyLimit, int groundLimit);

} // namespace life
