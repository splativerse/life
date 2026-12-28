#include <life/placement.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <numbers>
#include <queue>
#include <stdexcept>
#include <string_view>
#include <unordered_set>

namespace life {
namespace {
constexpr int candidatesPerLayer = 256;
constexpr double tuftRadiusM = .25; // each proxy represents a small clump
constexpr double stemGapM = .10;
double unit(std::uint64_t bits) { return double(bits >> 11) * 0x1p-53; }

struct Stream {
    std::size_t shape;
    std::uint64_t seed;
    double expected;
    int slot = 0;
    std::uint64_t key() const { return graph::mixed(seed + slot); }
    // One random draw in each unit interval gives floor(expected) trials
    // plus one with probability equal to the remaining fractional count.
    double priority() const { return (slot + unit(key())) / expected; }
};
} // namespace

std::vector<Placement> place(const GrowthReport& growth, const std::string& cellId,
                             double widthM, int canopyLimit, int groundLimit) {
    const auto& count = growth.viable.value;
    if (growth.viable.status != graph::Status::Available || !count.is() || count.isText ||
        !count.list.empty() || count.number != double(growth.shapes.size()))
        throw std::invalid_argument("Placement requires a resolved growth report");
    if (cellId.empty() || !std::isfinite(widthM) || widthM <= 0 || canopyLimit < 0 || groundLimit < 0)
        throw std::invalid_argument("Supply a stable cell ID, positive width and nonnegative placement limits");

    std::array<int,2> left{canopyLimit,groundLimit}, tried{};
    const auto later = [&](const Stream& a, const Stream& b) {
        if (a.priority() != b.priority()) return a.priority() > b.priority();
        return growth.shapes[a.shape].lineageId > growth.shapes[b.shape].lineageId;
    };
    using Queue = std::priority_queue<Stream,std::vector<Stream>,decltype(later)>;
    std::array<Queue,2> streams{Queue(later),Queue(later)};
    const auto cell = graph::keyed(graph::keyed(1,"life.placement"),cellId);
    std::unordered_set<std::string_view> seen;
    for (std::size_t i=0; i<growth.shapes.size(); ++i) {
        const auto& s = growth.shapes[i];
        if (s.lineageId.empty() || !seen.insert(s.lineageId).second || !(s.fraction > 0 && s.fraction <= 1)
            || !std::isfinite(s.crownRadiusM) || s.crownRadiusM <= 0)
            throw std::invalid_argument("Invalid lineage, projected cover or crown radius");
        const double radius = s.form == Form::Tuft ? std::max(tuftRadiusM,s.crownRadiusM) : s.crownRadiusM;
        const double ratio = widthM / radius;
        const double expected = s.fraction * ratio * ratio / std::numbers::pi;
        if (!std::isfinite(expected)) throw std::invalid_argument("Placement density outside numeric range");
        const auto lineage = graph::keyed(graph::keyed(cell,nameOf(s.stratum)),s.lineageId);
        if (expected > 0) streams[s.stratum == Stratum::Canopy ? 0 : 1].push({i,lineage,expected});
    }
    // The collision set includes accepted roots beyond the caller's caps.
    // Dropping detail in one layer must never move or reveal a different
    // stem in another. Stop once both requested prefixes are complete.
    std::vector<std::array<double,2>> occupied;
    std::vector<Placement> out;
    auto ready = [&](int layer) {
        return tried[layer] < candidatesPerLayer && !streams[layer].empty()
            && streams[layer].top().priority() < 1;
    };
    while (true) {
        const bool canopy = ready(0), ground = ready(1);
        if (!(left[0] && canopy) && !(left[1] && ground)) break;
        const int layer = !canopy || (ground && later(streams[0].top(),streams[1].top())) ? 1 : 0;
        auto& next = streams[layer];
        auto current = next.top();
        next.pop();
        const auto key = current.key();
        if (++tried[layer] < candidatesPerLayer) {
            ++current.slot;
            next.push(current);
        }
        const double east = (unit(graph::mixed(key+1))-.5)*widthM;
        const double north = (unit(graph::mixed(key+2))-.5)*widthM;
        if (std::any_of(occupied.begin(),occupied.end(),[&](const auto& p) {
            const double x = east-p[0], y = north-p[1];
            return x*x + y*y < stemGapM*stemGapM;
        })) continue;
        occupied.push_back({east,north});
        if (!left[layer]) continue;
        --left[layer];
        out.push_back({"growth-1-" + std::to_string(key),current.shape,east,north,360*unit(graph::mixed(key+3))});
    }
    return out;
}

std::vector<Shoot> spread(const std::vector<Stem>& stems, double widthM, std::size_t limit) {
    if (!(widthM > 0 && widthM <= 1e6))
        throw std::invalid_argument("Supply a bounded local patch in metres");
    constexpr double gap = .18;
    const double half = .5 * widthM;
    const auto inside = [half](double v) { return -half <= v && v < half; };
    const auto bin = [](double v) { return int(std::floor(v / gap)); };
    using Point = std::array<double,2>;
    std::map<std::pair<int,int>,std::vector<Point>> occupied;
    std::unordered_set<std::string_view> ids;
    struct Candidate { std::uint64_t order; Shoot shoot; };
    std::vector<Candidate> trials;
    for (std::size_t i=0; i<stems.size(); ++i) {
        const auto& stem = stems[i];
        if (stem.id.empty() || !ids.insert(stem.id).second || !inside(stem.eastM) || !inside(stem.northM)
            || !(stem.fraction >= 0 && stem.fraction <= 1) || !std::isfinite(stem.tuftHeightM)
            || stem.tuftHeightM < 0 || (stem.fraction > 0 && !stem.tuftHeightM))
            throw std::invalid_argument("Invalid stem, position or tuft growth");
        occupied[{bin(stem.eastM),bin(stem.northM)}].push_back({stem.eastM,stem.northM});
        if (!stem.fraction) continue;
        const auto seed = graph::keyed(graph::keyed(1,"life.spread"),stem.id);
        // Illustrative dispersal kernel. Uniform area trials attenuate
        // towards the margin. Local lineage cover controls recruitment.
        const double reach = std::clamp(4 * stem.tuftHeightM, .65, 1.65);
        const double density = std::min(1.,std::sqrt(8 * stem.fraction));
        for (int slot=0; slot<8; ++slot) {
            const auto key = graph::mixed(seed+slot);
            auto draw = [key](int j) { return unit(graph::mixed(key+j)); };
            const double r = std::sqrt(draw(1));
            if (draw(2) >= density*(1-r)) continue;
            const double angle = 2*std::numbers::pi*draw(3);
            const double x = stem.eastM + r*reach*std::cos(angle);
            const double z = stem.northM + r*reach*std::sin(angle);
            if (!inside(x) || !inside(z)) continue;
            const double h = stem.tuftHeightM * (.58+.36*draw(4)) * (1-.28*r);
            trials.push_back({key,{"shoot-1-"+std::to_string(key),i,x,z,h,360*draw(5)}});
        }
    }
    // A fixed priority gives the same winners across cell boundaries,
    // regardless of traversal order. A lower limit takes a prefix.
    std::sort(trials.begin(),trials.end(),[](const auto& a,const auto& b) { return a.order < b.order; });
    std::vector<Shoot> out;
    for (auto& candidate : trials) {
        if (out.size() == limit) break;
        const double x = candidate.shoot.eastM, z = candidate.shoot.northM;
        const int a = bin(x), b = bin(z);
        bool crowded = false;
        for (int i=a-1; i<=a+1 && !crowded; ++i) for (int j=b-1; j<=b+1; ++j) {
            const auto it = occupied.find({i,j});
            if (it == occupied.end()) continue;
            for (const auto& p : it->second)
                if ((p[0]-x)*(p[0]-x)+(p[1]-z)*(p[1]-z) < gap*gap) crowded = true;
        }
        if (crowded) continue;
        occupied[{a,b}].push_back({x,z});
        out.push_back(std::move(candidate.shoot));
    }
    return out;
}
} // namespace life
