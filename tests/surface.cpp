#include <life/surface.h>
#include <stdexcept>
#include <set>

using namespace life;
#define CHECK(cond) do { if (!(cond)) throw std::runtime_error(#cond); } while (false)

int main() {
    const auto pool=Pool::generate("habitat","1",42);
    std::set<std::pair<std::string,unsigned>> names;
    for (const auto& l : pool.lineages) {
        const auto prior=surface::palette(l,2);
        const auto shapes=surface::palette(l);
        CHECK(shapes.size()==prior.size()+(l.form==Form::Tuft));
        for (const auto& shape : shapes) {
            CHECK(names.emplace(shape.modelKey(),shape.variant).second);
            CHECK(shape.lineageId==l.id);
        }
        if (l.form!=Form::Tuft) continue;
        int count=0;
        for (unsigned n=0;n<1024;++n) {
            Entity e{std::to_string(n),l.id,{},l.form,l.stratum,1,1,30,.6,true};
            auto p=surface::select(e).value();
            CHECK(surface::select(e,2)->modelKey()==l.id);
            if (p.detail.empty()) { CHECK(p.variant==3); continue; }
            ++count;
            CHECK(p.modelKey()==shapes.back().modelKey() && p.flexible && !p.variant);
            e.eastM+=128;
            CHECK(p.modelKey()==surface::select(e)->modelKey());
            e.parentId="parent";
            CHECK(surface::select(e)->detail.empty());
            e.parentId.clear();
            for (double h : {.024,.14,1.61}) {
                e.heightM=h;
                CHECK(surface::select(e)->detail.empty());
            }
        }
        CHECK(count>0 && count<200);
    }
    CHECK(names.size()==48);
    try { surface::palette(pool.lineages.front(),4); }
    catch (const std::invalid_argument&) { return 0; }
    return 1;
}
