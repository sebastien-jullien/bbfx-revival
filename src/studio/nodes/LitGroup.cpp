#include "LitGroup.h"
#include "../../core/Animator.h"
#include "../../core/Stage.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace bbfx {

bool LitGroup::counts(const AnimationNode& target, const Stage* scene) {
    const auto* home = target.getStage().get();
    return target.isEnabled() && (!home || home == scene);
}

void LitGroup::gather(const AnimationNode& layer) {
    mLayer = &layer;
    if (std::exchange(mStrangers, false)) mSeen = ~0ul;
    // Une couche du décor commun compte les appareils de la scène à l'image.
    const auto* home = layer.getStage().get();
    take(home ? home : Stages::instance().getMix().to.get());
}

void LitGroup::take(const Stage* scene) {
    auto* animator = Animator::instance();
    if (!animator) return;
    if (std::exchange(mSeen, animator->getChanges()) != animator->getChanges()) {
        mParts.clear();
        for (const auto& link : animator->getLinks()) {
            if (link.fromNode != mLayer->getName()) continue;
            const auto* target = dynamic_cast<const light::LightTarget*>(animator->getRegisteredNode(link.toNode));
            if (target && std::ranges::none_of(mParts, [&](const Part& part) { return part.target == target; })) mParts.emplace_back().target = target;
        }
    }
    mScene = scene;
    for (auto& part : mParts) {
        if (!part.target) continue;
        const auto* node = dynamic_cast<const AnimationNode*>(part.target);
        part.sites = &part.target->sites();
        if (node && !counts(*node, scene)) part.lamps = 0;
        else measure(part, *part.sites);
    }
    relate();
    unite();
}

LitGroup::Share LitGroup::enter(const std::vector<light::CellSite>& sites) {
    // Un nœud a pu disparaître depuis le relevé de la couche, ou c'est une autre scène qui demande.
    if (const auto* scene = Stage::current().get(); mLayer && Animator::instance() && (mSeen != Animator::instance()->getChanges() || mScene != scene)) take(scene);
    // La liste donnée est celle du nœud, ou sa copie où les rangs comptent tous les appareils de la couche.
    auto part = std::ranges::find(mParts, &sites, &Part::sites);
    if (part == mParts.end() && !sites.empty())
        part = std::ranges::find_if(mParts, [&](const Part& one) {
            const auto* own = one.target ? &one.target->sites() : nullptr;
            return own && own->size() == sites.size() && own->front().place == sites.front().place && own->back().place == sites.back().place;
        });
    if (part == mParts.end()) {             // une liste que la couche ne connaissait pas encore
        mParts.emplace_back().sites = &sites;
        part = mParts.end() - 1;
        mStrangers = true;                  // le prochain relevé refait la liste
    }
    const bool counted = part->lamps > 0;
    measure(*part, sites);
    if (counted) settle(*part);
    else relate();
    unite();
    // Un appareil peut déjà porter son rang parmi tous ceux de la couche ; sinon, les nœuds se suivent.
    const bool ranked = !sites.empty() && sites.front().lamps >= mLamps;
    int first = 0;
    if (!ranked) for (auto one = mParts.begin(); one != part; ++one) first += one->lamps;
    return {first, std::max(mLamps, sites.empty() ? 1 : sites.front().lamps), part->gaps};
}

/// Le plus petit des deux ; zéro veut dire qu'il n'y en a pas.
static float lesser(float a, float b) { return a <= 0.0f ? b : b <= 0.0f ? a : std::min(a, b); }

void LitGroup::Spacing::take(const std::vector<Ogre::Vector3>& now) {
    if (now == places) return;
    places = now;
    gap = {};
    if (now.size() < 2) return;
    Ogre::Vector3 low = now.front(), high = low;
    for (const auto& place : now) { low.makeFloor(place); high.makeCeil(place); }
    const Ogre::Vector3 span = high - low;
    const int widest = span.x >= span.y && span.x >= span.z ? 0 : span.y >= span.z ? 1 : 2;
    // Moins d'un millième de l'étendue : au même niveau.
    const float real = std::max(span[widest] * std::min(1e-3f, 0.25f / static_cast<float>(now.size() - 1)), 1e-4f);
    std::vector<float> at(now.size()), gaps;
    for (int i = 0; i < 3; ++i) {
        std::ranges::transform(now, at.begin(), [i](const Ogre::Vector3& place) { return place[i]; });
        std::ranges::sort(at);
        gaps.clear();
        for (std::size_t k = 1; k < at.size(); ++k) if (const float one = at[k] - at[k - 1]; one > real) gaps.push_back(one);
        if (gaps.empty()) continue;
        std::ranges::sort(gaps);
        gap.least[i] = gaps.front();
        gap.usual[i] = gaps[(gaps.size() - 1) / 2];
    }
    // Les deux plus proches : rangées sur l'axe le plus long, seules les places voisines se comparent.
    auto sorted = now;
    std::ranges::sort(sorted, {}, [widest](const Ogre::Vector3& place) { return place[widest]; });
    float nearest = std::numeric_limits<float>::max();
    for (std::size_t a = 0; a < sorted.size(); ++a)
        for (std::size_t b = a + 1; b < sorted.size() && sorted[b][widest] - sorted[a][widest] < nearest; ++b)
            if (const float one = sorted[a].distance(sorted[b]); one > real) nearest = std::min(nearest, one);
    if (nearest < std::numeric_limits<float>::max()) gap.length = nearest;
}

void LitGroup::measure(Part& part, const std::vector<light::CellSite>& sites) {
    part.lamps = 0;
    part.gaps = {};
    if (sites.empty()) return;
    constexpr float kFar = std::numeric_limits<float>::max();
    float low[3] = {kFar, kFar, kFar}, high[3] = {-kFar, -kFar, -kFar};
    for (const auto& site : sites)
        for (int i = 0; i < 3; ++i) {
            const float at = site.place[i];
            low[i] = std::min(low[i], at);
            high[i] = std::max(high[i], at);
        }
    part.first = Ogre::Vector3(low);
    part.last = Ogre::Vector3(high);
    part.columns = std::max(sites.front().columns, 1);
    part.rows = std::max(sites.front().rows, 1);
    const auto columns = static_cast<std::size_t>(part.columns);
    // Chacun est tourné à sa façon : sur un axe, l'écart entre cellules est celui de l'appareil qui s'y étend le plus.
    const auto widen = [](Gap& gap, const Ogre::Vector3& step) {
        const bool fresh = gap.length <= 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float one = std::abs(step[i]);
            gap.usual[i] = std::max(gap.usual[i], one);
            gap.least[i] = fresh ? one : std::min(gap.least[i], one);
        }
        gap.length = std::max(gap.length, step.length());
    };
    mPlaces.clear();
    int least = sites.front().lamp, most = least;
    for (std::size_t start = 0, next = 1; next <= sites.size(); ++next) {
        if (next < sites.size() && sites[next].cell != 0) continue;     // deux voisins symétriques ont le même rang : c'est la première cellule qui dit un nouvel appareil
        const auto& corner = sites[start].place;
        mPlaces.push_back((corner + sites[next - 1].place) * 0.5f);
        if (columns > 1 && start + 1 < next) widen(part.gaps.column, sites[start + 1].place - corner);
        if (part.rows > 1 && start + columns < next) widen(part.gaps.row, sites[start + columns].place - corner);
        least = std::min(least, sites[start].lamp);
        most = std::max(most, sites[start].lamp);
        start = next;
    }
    part.lamps = most - least + 1;
    part.lampSpacing.take(mPlaces);
}

/// Un nœud d'un seul appareil, ou d'une seule rangée, ne dit rien de l'écart qui le sépare des autres : il se lit d'un nœud
/// à l'autre. Quarante-huit nœuds d'une barre valent un nœud de quarante-huit barres.
void LitGroup::relate() {
    mPlaces.clear();
    for (const auto& part : mParts) if (part.lamps) mPlaces.push_back((part.first + part.last) * 0.5f);
    mPartSpacing.take(mPlaces);
    mBetween = mPartSpacing.gap;
    for (const auto& part : mParts)
        for (int i = 0; part.lamps && i < 3; ++i) {
            mBetween.usual[i] = lesser(mBetween.usual[i], part.lampSpacing.gap.usual[i]);
            mBetween.least[i] = lesser(mBetween.least[i], part.lampSpacing.gap.least[i]);
        }
    for (auto& part : mParts) if (part.lamps) settle(part);
}

void LitGroup::settle(Part& part) const {
    auto& lamp = part.gaps.lamp = part.lampSpacing.gap;
    for (int i = 0; i < 3; ++i)
        if (lamp.usual[i] <= 0.0f) {
            lamp.usual[i] = mBetween.usual[i];
            lamp.least[i] = mBetween.least[i];
        }
    if (lamp.length <= 0.0f) lamp.length = mBetween.length;
    // Sur chaque axe, le plus petit pas qui en soit un.
    for (int i = 0; i < 3; ++i) {
        const float span = part.last[i] - part.first[i];
        float step = 0.0f;
        for (const auto* gap : {&part.gaps.column, &part.gaps.row, &part.gaps.lamp})
            if (const float one = gap->usual[i]; one > std::max(1e-3f * span, 1e-4f)) step = lesser(step, one);
        part.low[i] = part.first[i] - step * 0.5f;
        part.high[i] = part.last[i] + step * 0.5f;
        part.step[i] = step;
    }
}

void LitGroup::unite() {
    constexpr float kFar = std::numeric_limits<float>::max();
    mLow = Ogre::Vector3(kFar);
    mHigh = Ogre::Vector3(-kFar);
    mStep = Ogre::Vector3(kFar);
    mLamps = 0;
    mColumns = mRows = 1;
    for (const auto& part : mParts) {
        if (!part.lamps) continue;
        mLow.makeFloor(part.low);
        mHigh.makeCeil(part.high);
        for (int i = 0; i < 3; ++i) if (part.step[i] > 1e-4f) mStep[i] = std::min(mStep[i], part.step[i]);
        mLamps += part.lamps;
        mColumns = std::max(mColumns, part.columns);
        mRows = std::max(mRows, part.rows);
    }
}

} // namespace bbfx
