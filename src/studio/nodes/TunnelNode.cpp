#include "TunnelNode.h"
#include "../../audio/Sound.h"
#include "../../core/KeptGlState.h"
#include "../../core/Meter.h"
#include "../../core/PrimitiveNodes.h"
#include "../../fx/Picture.h"

#include <OgreHardwareBufferManager.h>
#include <OgreSceneManager.h>
#include <OgreSceneNode.h>

#include <algorithm>
#include <cmath>

namespace bbfx {

namespace {
constexpr float kPi = 3.14159265f, kDegree = kPi / 180.0f;
constexpr double kTwoPi = 6.283185307179586;
constexpr double kCycle = 1200.0;           // anneaux et images se comptent modulo ce nombre, que 1 à 4 divisent
constexpr int kPastWide = 8, kPastHigh = 8, kPastWidth = 384, kPastHeight = 216;
constexpr int kPastCount = kPastWide * kPastHigh;

/// Une section, vue de l'axe : distance de la paroi dans chaque direction. Les mêmes formules sont dans tunnel.glsl.
struct Section { const char* name; int walls; float start; };      // parois ; degrés du premier angle, en bas à droite
constexpr Section kSections[] = {{"round", 4, -45.0f}, {"square", 4, -45.0f}, {"hexagon", 6, -30.0f}, {"star", 5, -18.0f}, {"corridor", 6, -26.565051f}, {"slit", 8, -71.565051f}};
constexpr float kStarTip = 1.35f, kStarHollow = 0.7f;

float sectionRadius(int which, float a) {
    const float c = std::abs(std::cos(a)), s = std::abs(std::sin(a));
    switch (which) {
    case 1: return 0.886f / std::max(c, s);
    case 2: { const float third = kPi / 3.0f, x = a + third * 0.5f; return 0.952f / std::cos(x - third * std::floor(x / third) - third * 0.5f); }
    case 3: {
        const float fifth = 0.4f * kPi, half = 0.2f * kPi, x = a - 0.5f * kPi, in = x - fifth * std::floor(x / fifth), to = std::min(in, fifth - in);
        return kStarTip * kStarHollow * std::sin(half) / (kStarTip * std::sin(to) + kStarHollow * std::sin(half - to));
    }
    case 4: return 1.0f / std::max(c / 1.6f, s / 0.8f);
    case 5: return 1.0f / std::max(c / 0.5f, s / 1.5f);
    default: return 1.0f;
    }
}

float wrapped(double value) { return static_cast<float>(value - std::floor(value)); }
std::string sourcePort(int i) { return i == 0 ? "material_source" : "source_" + std::to_string(i + 1); }
} // namespace

TunnelNode::TunnelNode(const std::string& name, Ogre::SceneManager* scene) : AnimationNode(name), mScene(scene) {
    NodeSettings(*this, mSpec)
        .choice("section", "Section", "round", {"round", "square", "hexagon", "star", "corridor", "slit"})
        .choice("second_section", "Second section", "square", {"round", "square", "hexagon", "star", "corridor", "slit"}, "Where Passage leads")
        .number("passage", "Passage", 0.0f, 0.0f, 1.0f, "From the first section to the second")
        .place("position", Ogre::Vector3(0.0f, 0.0f, 200.0f), "Put it where the camera is: the tunnel runs from there")
        .place("rotation", Ogre::Vector3::ZERO)
        .number("size", "Size", 100.0f, 1.0f, 1000.0f, "Width of the tunnel")
        .number("speed", "Speed", 1.0f, -16.0f, 16.0f, "Rings per beat")
        .number("ring", "Ring length", 40.0f, 2.0f, 400.0f, "Rings measure everything: speed, bends, divisions, slabs")
        .number("length", "Length", 30.0f, 4.0f, 200.0f, "Rings seen ahead")
        .number("behind", "Behind", 2.0f, 0.0f, 50.0f, "Rings kept behind the place")
        // Trajet
        .choice("path", "Path", "curve", {"straight", "curve", "helix", "coaster", "chance"})
        .number("bend", "Bends", 0.4f, 0.0f, 1.0f, "How strongly the path turns")
        .number("bend_length", "Bend length", 24.0f, 2.0f, 200.0f, "Rings from one bend to the next")
        .count("seed", "Chance", 1, 1, 9999, "Another number, another path")
        .number("twist", "Twist", 0.0f, -0.25f, 0.25f, "Turns of the wall from one ring to the next")
        .number("roll", "Roll", 0.0f, -4.0f, 4.0f, "The whole tunnel turns around its axis: turns per beat")
        .number("squeeze", "Squeeze", 0.0f, 0.0f, 1.0f, "Narrow passages along the way")
        .number("squeeze_length", "Squeeze length", 12.0f, 1.0f, 100.0f, "Rings from one narrow passage to the next")
        .number("wave", "Wave", 0.0f, 0.0f, 1.0f, "A wave runs along the wall")
        .number("wave_length", "Wave length", 6.0f, 0.5f, 100.0f, "Rings from one crest to the next")
        .number("wave_speed", "Wave speed", 0.5f, -8.0f, 8.0f, "Crests per beat")
        .number("sound", "Sound", 0.0f, 0.0f, 2.0f, "Every ring widens with its own note: low ones near, high ones far")
        .number("hits", "Hits", 0.0f, 0.0f, 1.0f, "A swelling runs away on every kick")
        // Embranchements
        .number("fork_every", "Divide every", 0.0f, 0.0f, 256.0f, "Rings from one division to the next, as close as the bends allow. 0: never")
        .choice("fork_by", "Way chosen by", "turns", {"turns", "chance", "music", "hand"},
                "turns: right, then left. music: low notes go left, high notes go right. hand: the Branch setting decides")
        .number("branch", "Branch", 1.0f, -1.0f, 1.0f, "By hand: below 0, left; above, right. Read a little before the division")
        // Habillage
        .text("material", "Material", "Matter/Matte Black", "Of the wall: a physical material, or any other for its picture", ParamType::MATERIAL)
        .link("material_source", "Link a video, a texture or a mix: it is laid along the wall")
        .link("source_2", "A second picture")
        .link("source_3", "A third picture")
        .link("source_4", "A fourth picture")
        .choice("picture_order", "Pictures follow", "rings", {"rings", "walls", "chance"}, "Several pictures: which one goes where")
        .choice("picture_top", "Top of the picture", "far end", {"far end", "ceiling"}, "ceiling: the pictures stand upright on both sides")
        .number("across", "Pictures around", 0.0f, 0.0f, 32.0f, "0: one per wall")
        .number("along", "Rings per picture", 0.0f, 0.0f, 64.0f, "0: the picture keeps its proportions")
        .number("scroll", "Slide along", 0.0f, -8.0f, 8.0f, "Pictures per beat")
        .number("scroll_around", "Slide around", 0.0f, -8.0f, 8.0f, "Pictures per beat")
        .toggle("mirror", "Mirror", false, "Every other picture is turned over: no seam shows")
        .number("cascade", "Cascade", 0.0f, -1.0f, 1.0f, "The first picture runs from ring to ring: beats of delay for each. Below 0, it comes from the far end")
        .number("screen", "Screen light", 1.0f, 0.0f, 10.0f, "0: the picture is painted on. Above: it shines like a screen")
        .number("recolor", "Two colors", 0.0f, 0.0f, 1.0f, "The picture gives up its own colors for these two: one for its darks, one for its lights")
        .color("darks", "Color of the darks", Ogre::ColourValue(0.35f, 0.05f, 0.6f))
        .color("lights", "Color of the lights", Ogre::ColourValue(0.6f, 0.9f, 1.0f))
        // Dalles
        .choice("slabs", "Slabs", "one piece each", {"none", "one piece each", "whole picture", "a picture of its own"})
        .count("slabs_around", "Slabs around", 0, 0, 64, "0: one per picture")
        .count("slabs_along", "Slabs per ring", 1, 1, 16)
        .number("gap", "Joint", 0.04f, 0.0f, 0.9f, "Width of the joints between the slabs")
        .number("removed", "Missing slabs", 0.0f, 0.0f, 1.0f, "Share of the slabs taken away: what is outside shows")
        .choice("slab_notes", "Notes go", "chance", {"around", "away", "chance"}, "Which slab hears which note")
        .number("slab_sound", "Slab notes", 0.0f, 0.0f, 1.0f, "Every slab lights up on its own note")
        // Lumières
        .color("color", "Light of the joints", Ogre::ColourValue(0.2f, 0.7f, 1.0f))
        .number("joints", "Joint light", 1.0f, 0.0f, 10.0f)
        .color("second", "Running light", Ogre::ColourValue(1.0f, 0.4f, 0.8f))
        .number("runs", "Running light strength", 0.0f, 0.0f, 10.0f, "A light runs away on every kick")
        .number("glow", "Glow", 1.0f, 0.0f, 10.0f, "Multiplies the light of the material")
        .number("ahead", "Point ahead", 6.0f, 0.0f, 100.0f, "Rings from the place to the point given by the outputs: put a lamp, an object or a text there")
        .toggle("shadow", "Shadow", false, "Only lamps inside, and what comes through the missing slabs, light the wall");
    setParamSpec(&mSpec);
    addOutput(new AnimationPort("entity"));
    for (const char* output : {"ahead.x", "ahead.y", "ahead.z", "turn.x", "turn.y", "turn.z", "forking"}) addOutput(new AnimationPort(output));
    mColor = std::make_unique<ColorSetting>(*this, mSpec, "color");
    mSecond = std::make_unique<ColorSetting>(*this, mSpec, "second");
    mDarks = std::make_unique<ColorSetting>(*this, mSpec, "darks");
    mLights = std::make_unique<ColorSetting>(*this, mSpec, "lights");
    if (!mScene) return;
    static int sCount = 0;
    const auto id = std::to_string(++sCount);
    mPastOf.clear();
    mNode = mScene->getRootSceneNode()->createChildSceneNode();
    Meter::own(*mNode, *this);
    mMatter = std::make_unique<OwnMatter>("BBFx/TunnelMatter");
    mBody = std::make_unique<Drawable>("Tunnel_" + id);
    mBody->setMaterial(mMatter->get());
    build();
    mNode->attachObject(mBody.get());
}

TunnelNode::~TunnelNode() { cleanup(); }

void TunnelNode::restartAt(double) {
    for (auto* pace : {&mPace, &mRoll, &mWaves, &mScroll, &mShift, &mTwists, &mSqueezes, &mRipples, &mPictures, &mBends}) pace->restart();
    mWay.restart();
    mSides.clear();
    mPastOf.clear();
}

float TunnelNode::pick(const char* name) const {
    const auto* param = mSpec.getParam(name);
    return static_cast<float>(std::max<std::ptrdiff_t>(std::find(param->choices.begin(), param->choices.end(), param->stringVal) - param->choices.begin(), 0));
}

/// Un tronçon, répété autant de fois qu'il faut : ses côtés passent par les angles de toutes les sections.
void TunnelNode::build() {
    std::vector<float> all;
    for (int i = 0; i < 72; ++i) all.push_back(-45.0f + 5.0f * static_cast<float>(i));
    const auto corners = [&all](float start, float step, int count) {
        for (int i = 0; i < count; ++i) {
            const float a = start + step * static_cast<float>(i) + 45.0f;
            all.push_back(a - 360.0f * std::floor(a / 360.0f) - 45.0f);
        }
    };
    corners(18.0f, 36.0f, 10);
    for (const float one : {26.565051f, 71.565051f}) { corners(one, 180.0f, 2); corners(-one, 180.0f, 2); }
    std::sort(all.begin(), all.end());
    mAngles.clear();
    for (const float a : all) if (mAngles.empty() || a - mAngles.back() > 0.01f) mAngles.push_back(a);

    const std::size_t sides = mAngles.size();
    auto& buffers = Ogre::HardwareBufferManager::getSingleton();
    mSection = buffers.createVertexBuffer(sizeof(Corner), sides * 4, Ogre::HBU_CPU_TO_GPU);
    mCut = {-1, -1, 0.0f};              // un tampon neuf est à remplir
    auto& part = mBody->addPart();
    part.vertices = std::make_unique<Ogre::VertexData>();
    part.vertices->vertexCount = static_cast<Ogre::uint32>(sides * 4);
    auto* declaration = part.vertices->vertexDeclaration;
    declaration->addElement(0, 0, Ogre::VET_FLOAT4, Ogre::VES_POSITION);
    declaration->addElement(0, offsetof(Corner, normal), Ogre::VET_FLOAT3, Ogre::VES_NORMAL);
    for (unsigned short i = 0; i < 8; ++i) declaration->addElement(1, i * 16u, Ogre::VET_FLOAT4, Ogre::VES_TEXTURE_COORDINATES, i);
    part.vertices->vertexBufferBinding->setBinding(0, mSection);
    makeRoom(256);
    std::vector<std::uint16_t> indexes;
    for (std::size_t i = 0; i < sides; ++i) {
        const auto a = static_cast<std::uint16_t>(i * 4);
        for (const int k : {0, 1, 2, 2, 1, 3}) indexes.push_back(static_cast<std::uint16_t>(a + k));
    }
    part.indexes = std::make_unique<Ogre::IndexData>();
    part.indexes->indexCount = static_cast<Ogre::uint32>(indexes.size());
    part.indexes->indexBuffer = buffers.createIndexBuffer(Ogre::HardwareIndexBuffer::IT_16BIT, indexes.size(), Ogre::HBU_GPU_ONLY);
    part.indexes->indexBuffer->writeData(0, part.indexes->indexBuffer->getSizeInBytes(), indexes.data(), true);
    part.operation.vertexData = part.vertices.get();
    part.operation.indexData = part.indexes.get();
    part.operation.operationType = Ogre::RenderOperation::OT_TRIANGLE_LIST;
    part.operation.numberOfInstances = 0u;
}

void TunnelNode::makeRoom(std::size_t pieces) {
    if (pieces <= mRoom) return;
    mRoom = std::max<std::size_t>(pieces, mRoom * 2);
    mPieces = Ogre::HardwareBufferManager::getSingleton().createVertexBuffer(sizeof(Piece), mRoom, Ogre::HBU_CPU_TO_GPU);
    mPieces->setIsInstanceData(true);
    mPieces->setInstanceDataStepRate(1);
    mBody->getParts().front()->vertices->vertexBufferBinding->setBinding(1, mPieces);
}

void TunnelNode::takeSection() {
    const int first = static_cast<int>(pick("section")), second = static_cast<int>(pick("second_section"));
    const float passage = std::clamp(in("passage"), 0.0f, 1.0f);
    if (mCut != std::tuple(first, second, passage)) cutSection(first, second, passage);
    const Ogre::Vector4 sections(static_cast<float>(first), static_cast<float>(second), passage, mMiddle);
    mMatter->shape("sections", sections);
    for (int t = 0; t < static_cast<int>(mMatter->get()->getNumTechniques()); ++t) mMatter->pass(t)->getFragmentProgramParameters()->setNamedConstant("sections", sections);
}

void TunnelNode::cutSection(int first, int second, float passage) {
    mCut = {first, second, passage};
    const std::size_t sides = mAngles.size();
    std::vector<Ogre::Vector2> at(sides + 1, Ogre::Vector2::ZERO);
    std::vector<float> share(sides + 1, 0.0f);
    // Chaque section compte son tour depuis son premier angle : une image commence toujours au bord d'une paroi.
    float around = 0.0f;
    mReach = 0.0f;
    for (const auto& [which, part] : {std::pair(first, 1.0f - passage), std::pair(second, passage)}) {
        std::vector<float> gone(sides + 1, 0.0f);
        Ogre::Vector2 before = Ogre::Vector2::ZERO;
        float start = 0.0f;
        for (std::size_t i = 0; i <= sides; ++i) {
            const float degrees = i < sides ? mAngles[i] : mAngles[0] + 360.0f, a = degrees * kDegree, r = sectionRadius(which, a);
            const Ogre::Vector2 here(std::cos(a) * r, std::sin(a) * r);
            if (i) gone[i] = gone[i - 1] + (here - before).length();
            if (std::abs(degrees - kSections[which].start) < 0.02f) start = gone[i];
            before = here;
            at[i] += here * part;
            mReach = std::max(mReach, r);
        }
        at[sides] = at[0];          // le même point, à la dernière décimale : sans quoi le tour s'ouvre d'un cheveu
        for (std::size_t i = 0; i <= sides; ++i) share[i] += part * (gone[i] - start) / gone[sides];
        around += part * gone[sides];
    }
    mAround = around;
    mWalls = kSections[first].walls;
    for (std::size_t i = 0; i < sides; ++i) if (std::abs(mAngles[i]) < 0.01f) mMiddle = share[i];

    std::vector<Ogre::Vector2> facing(sides);          // vers l'intérieur
    for (std::size_t i = 0; i < sides; ++i) {
        const auto along = at[i + 1] - at[i];
        facing[i] = Ogre::Vector2(-along.y, along.x).normalisedCopy();
    }
    std::vector<Corner> corners(sides * 4);
    for (std::size_t i = 0; i < sides; ++i)
        for (std::size_t k = 0; k < 4; ++k) {
            const std::size_t right = k & 1, point = i + right;
            // Une paroi courbe est lisse ; un angle vif le reste.
            const auto& other = facing[right ? (i + 1) % sides : (i + sides - 1) % sides];
            const auto normal = facing[i].dotProduct(other) > 0.97f ? (facing[i] + other).normalisedCopy() : facing[i];
            corners[i * 4 + k] = {{at[point].x, at[point].y, share[point], k > 1 ? 1.0f : 0.0f}, {normal.x, normal.y, 0.0f}};
        }
    mSection->writeData(0, mSection->getSizeInBytes(), corners.data(), true);
}

/// Le côté pris à cet embranchement. Il ne change plus une fois qu'on en approche.
int TunnelNode::chosen(long long fork) {
    if (const auto known = mSides.find(fork); known != mSides.end()) return known->second;
    const auto& by = mSpec.getParam("fork_by")->stringVal;
    if (by == "hand") return in("branch") < 0.0f ? -1 : 1;
    if (by == "music") return Sound::instance().low() > Sound::instance().high() ? -1 : 1;
    if (by == "chance") {
        auto n = static_cast<unsigned long long>(fork) * 0x9E3779B97F4A7C15ull + static_cast<unsigned long long>(mSpec.getParam("seed")->intVal) * 0xBF58476D1CE4E5B9ull;
        n ^= n >> 31; n *= 0x94D049BB133111EBull; n ^= n >> 29;
        return n & 1024 ? 1 : -1;
    }
    return fork & 1 ? 1 : -1;
}

void TunnelNode::placeRings(double here, double beat) {
    const float half = 0.5f * std::max(in("size"), 1.0f);
    const float squeeze = std::clamp(in("squeeze"), 0.0f, 1.0f), wave = std::clamp(in("wave"), 0.0f, 1.0f), sound = std::max(in("sound"), 0.0f), hits = std::clamp(in("hits"), 0.0f, 1.0f);
    const double squeezeLength = std::max(in("squeeze_length"), 0.5f) * mRing, waveLength = std::max(in("wave_length"), 0.25f) * mRing;
    const float widest = 1.0f + 0.3f * wave + 0.35f * hits + 0.4f * sound;

    TunnelWay::Settings settings;
    settings.path = mSpec.getParam("path")->stringVal;
    settings.bend = std::clamp(in("bend"), 0.0f, 1.0f);
    settings.bendLength = std::max(in("bend_length"), 0.5f) * mRing;
    settings.seed = mSpec.getParam("seed")->intVal;
    settings.forkEvery = std::max(in("fork_every"), 0.0f) * mRing;
    settings.reach = half * mReach * widest;
    settings.unit = mRing;
    const double length = std::max(in("length"), 1.0f) * mRing, behind = std::max(in("behind"), 0.0f) * mRing, lead = std::clamp<double>(in("ahead") * mRing, 0.0, length);
    settings.turned = mBends.at(here / mRing, mRing / std::max(settings.bendLength, 1.0));
    if (mWay.set(settings, here, behind, length)) mSides.clear();
    const auto side = [this](long long fork) { return chosen(fork); };
    if (mWay.hasForks()) {
        // Le choix se fait quand le point en avant atteint l'embranchement, et tient tant qu'on le voit.
        const auto from = mWay.periodOf(here - behind - mWay.getForkLength()), to = mWay.periodOf(here + lead);
        for (auto n = from; n <= to; ++n) mSides.emplace(n, chosen(n));
        std::erase_if(mSides, [&](const auto& one) { return one.first < from || mWay.entryOf(one.first) > here + length; });
    } else {
        mSides.clear();
    }

    int perRing = std::clamp(static_cast<int>(std::ceil(mRing / (0.35 * half))), 1, 12);
    auto conduits = mWay.trace(here, behind, length, mRing / perRing, side);
    const auto count = [&conduits] { std::size_t sum = 0; for (const auto& conduit : conduits) sum += conduit.size(); return sum; };
    // Un tunnel immense prend des tronçons plus longs : coupé, il laisserait voir le vide.
    while (count() > kMostRings && perRing > 1) {
        perRing = std::clamp(static_cast<int>(static_cast<std::size_t>(perRing) * kMostRings / count()), 1, perRing - 1);
        conduits = mWay.trace(here, behind, length, mRing / perRing, side);
    }
    const double step = mRing / perRing;

    // Grosseur de la paroi, au fil du trajet.
    const auto& bands = Sound::instance().getBands();
    const auto& kick = Sound::instance().kick();
    const double beatsPerSecond = RootTimeNode::instance() ? RootTimeNode::instance()->getBPM() / 60.0 : 2.0;
    const double run = kick.age * beatsPerSecond * length;         // un coup traverse le tunnel en un battement
    const float left = run < length ? kick.strength * static_cast<float>(1.0 - run / length) : 0.0f;
    const double rings = here / mRing;
    const double crest = std::fmod(mRipples.at(rings, mRing / waveLength) - mWaves.at(beat, in("wave_speed"), true), 1.0);
    const double narrowest = std::fmod(mSqueezes.at(rings, mRing / squeezeLength) + 0.5, 1.0);
    const auto sizeAt = [&](double at) {
        float size = 1.0f;
        if (wave > 0.0f) size += 0.3f * wave * std::sin(static_cast<float>(kTwoPi * ((at - here) / waveLength + crest)));
        if (sound > 0.0f) {
            const double x = std::clamp((at - here) / length, 0.0, 1.0) * (Sound::kBands - 1);
            const auto low = static_cast<std::size_t>(x), high = std::min<std::size_t>(low + 1, Sound::kBands - 1);
            size += 0.4f * sound * (bands[low] + (bands[high] - bands[low]) * static_cast<float>(x - static_cast<double>(low)));
        }
        if (hits > 0.0f && left > 0.0f) { const auto away = static_cast<float>((at - here - run) / (1.5 * mRing)); size += 0.35f * hits * left * std::exp(-away * away); }
        if (squeeze > 0.0f) {
            const float narrow = 0.5f + 0.5f * std::cos(static_cast<float>(kTwoPi * ((at - here) / squeezeLength + narrowest)));
            size *= 1.0f - 0.65f * squeeze * narrow * narrow;
        }
        return half * std::max(size, 0.3f);
    };

    const double twist = in("twist") / mRing, wound = std::fmod(mTwists.at(rings, in("twist")) + mRoll.at(beat, in("roll"), true), 1.0);
    const double ringBase = std::floor(here / mRing / kCycle) * kCycle, grainCycle = 600.0 * mRing;
    const double pictureLength = std::max<double>(mPictureLength, 1e-3), pictures = mPictures.at(rings, mRing / pictureLength) + mScroll.at(beat, in("scroll"), true);
    const double pictureHere = pictures - std::floor(pictures / kCycle) * kCycle;
    // Le grain de la matière va et vient : il reste précis, et ne saute jamais.
    const auto grainAt = [grainCycle](double at) { const double x = at - 2.0 * grainCycle * std::floor(at / (2.0 * grainCycle)); return static_cast<float>(std::abs(x - grainCycle)); };
    mDrawn.clear();
    Ogre::Vector3 low(1e9f), high(-1e9f);
    for (const auto& conduit : conduits)
        for (std::size_t i = 0; i < conduit.size(); ++i) {
            const auto& a = conduit[i];
            low.makeFloor(a.place);
            high.makeCeil(a.place);
            if (i + 1 == conduit.size()) break;
            const auto& b = conduit[i + 1];
            if (b.at - a.at < 1e-4 * mRing) continue;
            Piece piece{};
            const auto end = [&](const TunnelWay::Ring& ring, float (&place)[4], float (&turn)[4], float (&shape)[4], float apart) {
                place[0] = ring.place.x; place[1] = ring.place.y; place[2] = ring.place.z;
                place[3] = static_cast<float>(ring.at / mRing - ringBase);
                turn[0] = ring.turn.x; turn[1] = ring.turn.y; turn[2] = ring.turn.z; turn[3] = ring.turn.w;
                shape[0] = sizeAt(ring.at); shape[1] = ring.wide; shape[3] = apart;
            };
            // Hors d'un embranchement, il n'y a pas d'autre conduit à percer.
            end(a, piece.placeA, piece.turnA, piece.shapeA, a.apart);
            end(b, piece.placeB, piece.turnB, piece.shapeB, b.forking ? b.apart : a.apart);
            piece.shapeA[2] = static_cast<float>(kTwoPi * wrapped((a.at - here) * twist + wound));
            piece.shapeB[2] = piece.shapeA[2] + static_cast<float>(kTwoPi * (b.at - a.at) * twist);
            piece.grain[0] = grainAt(a.at);
            piece.grain[1] = grainAt(b.at);
            piece.more[0] = static_cast<float>((a.at - here) / pictureLength + pictureHere);
            piece.more[1] = static_cast<float>((b.at - here) / pictureLength + pictureHere);
            const double little = 0.25 * step;
            piece.more[2] = static_cast<float>((sizeAt(a.at + little) - sizeAt(a.at - little)) / (2.0 * little));
            piece.more[3] = static_cast<float>((sizeAt(b.at + little) - sizeAt(b.at - little)) / (2.0 * little));
            mDrawn.push_back(piece);
        }
    auto& part = *mBody->getParts().front();
    makeRoom(mDrawn.size());
    if (!mDrawn.empty()) mPieces->writeData(0, mDrawn.size() * sizeof(Piece), mDrawn.data(), true);
    part.operation.numberOfInstances = static_cast<std::uint32_t>(mDrawn.size());
    const float room = settings.reach * 1.6f;
    mBody->setBounds(Ogre::AxisAlignedBox(low - Ogre::Vector3(room), high + Ogre::Vector3(room)));
    mMatter->shape("wallTurn", Ogre::Vector4(static_cast<float>(kTwoPi * twist), 0.0f, 0.0f, 0.0f));

    const auto point = mWay.ahead(here, lead, side);
    const auto place = mNode->getPosition() + mNode->getOrientation() * point.place;
    Ogre::Matrix3 turned;
    (mNode->getOrientation() * point.turn).ToRotationMatrix(turned);
    Ogre::Radian y, x, z;
    turned.ToEulerAnglesYXZ(y, x, z);
    const auto give = [this](const char* name, float value) { getOutputs().at(name)->setValue(value); };
    give("ahead.x", place.x); give("ahead.y", place.y); give("ahead.z", place.z);
    give("turn.x", x.valueDegrees()); give("turn.y", y.valueDegrees()); give("turn.z", z.valueDegrees());
    const float forking = mWay.forking(here);
    give("forking", forking > 0.0f ? forking * static_cast<float>(side(mWay.periodOf(here))) : 0.0f);
}

/// Garde les dernières images d'une source, à pas réguliers : chaque anneau en montre une d'un autre moment.
void TunnelNode::keepPast(const std::string& picture, double beat) {
    const float cascade = std::clamp(in("cascade"), -1.0f, 1.0f);
    if (picture.empty() || cascade == 0.0f) { mPastOf.clear(); return; }
    const auto source = pictureTexture(picture);
    if (!source) { mPastOf.clear(); return; }
    static int sCount = 0;
    if (!mPast) mPast.rebuild("TunnelPast_" + std::to_string(++sCount), kPastWide * kPastWidth, kPastHigh * kPastHeight, Ogre::PF_BYTE_RGBA, Ogre::TU_RENDERTARGET);
    // Un pas arrondi : les images gardées resservent tant que les réglages bougent peu.
    const double needed = std::max(std::abs(cascade) * std::max(in("length"), 1.0f), 0.25f) / (kPastCount - 2.0), step = std::exp2(std::ceil(std::log2(needed) * 2.0) * 0.5);
    const auto now = static_cast<long long>(std::floor(beat / step));
    long long missing = now - mPastAt;
    if (mPastOf != picture || mPastStep != step || missing < 0 || missing > kPastCount) missing = kPastCount;      // tout est à refaire
    mPastOf = picture; mPastStep = step; mPastAt = now;
    if (!missing) return;
    const KeptGlState kept;
    gl::load();
    gl::drawInto(gl::idOf(mPast.get()), kPastWide * kPastWidth, kPastHigh * kPastHeight);
    if (!mCopy.use()) return;
    mCopy.read("imageTex", gl::idOf(source));
    for (long long i = now - missing + 1; i <= now; ++i) {
        const auto slot = static_cast<int>(((i % kPastCount) + kPastCount) % kPastCount);
        glViewport(slot % kPastWide * kPastWidth, slot / kPastWide * kPastHeight, kPastWidth, kPastHeight);
        gl::drawScreen();
    }
    if (RootTimeNode::instance() && RootTimeNode::instance()->getFixedStep() > 0.0f) glFlush();
}

void TunnelNode::paper(double here, double beat) {
    std::vector<std::string> pictures;
    bool holes = false;
    auto& preload = Preload::instance();
    for (int i = 0; i < kPictures; ++i) {
        const auto port = sourcePort(i);
        auto name = linkedPicture(*this, port.c_str());
        if (name.empty() || !preload.readyPicture(name)) continue;
        holes = holes || linkedSeeThrough(*this, port.c_str());
        pictures.push_back(std::move(name));
    }
    mMatter->wear(mSpec.getParam("material")->stringVal, "", 0.0f);
    keepPast(pictures.empty() ? std::string() : pictures.front(), beat);
    auto* pass = mMatter->pass();
    const auto lay = [pass](int unit, const std::string& name) {
        auto* state = pass->getTextureUnitState(static_cast<unsigned short>(unit));
        const auto& wanted = name.empty() ? std::string(matter::kNoPicture) : name;
        if (state->getTextureName() != wanted) state->setTextureName(wanted);
    };
    Ogre::Vector4 shapes(1.0f);         // largeur sur hauteur de chaque image
    for (int i = 0; i < kPictures; ++i) {
        const bool there = i < static_cast<int>(pictures.size());
        lay(4 + i, there ? pictures[static_cast<std::size_t>(i)] : std::string());
        if (!there) continue;
        if (const auto texture = pictureTexture(pictures[static_cast<std::size_t>(i)]); texture && texture->getHeight())
            shapes[static_cast<std::size_t>(i)] = std::clamp(static_cast<float>(texture->getWidth()) / static_cast<float>(texture->getHeight()), 0.05f, 20.0f);
    }
    lay(8, mPastOf.empty() || !mPast ? std::string() : mPast->getName());
    const float opacity = matter::get(*mMatter->get(), "color").w;
    if (pass->getDepthWriteEnabled() == (opacity < 1.0f || holes)) matter::setOpacity(*mMatter->get(), opacity, holes);

    const float half = 0.5f * std::max(in("size"), 1.0f), around = mAround * half;
    const int asked = static_cast<int>(std::lround(std::clamp(in("across"), 0.0f, 32.0f))), across = asked > 0 ? asked : mWalls;
    const bool upright = pick("picture_top") > 0.5f;
    const float wide = around / static_cast<float>(across);
    mPictureLength = in("along") > 0.0f ? in("along") * mRing : upright ? wide * shapes[0] : wide / shapes[0];

    const int kind = static_cast<int>(pick("slabs")), slabsAsked = mSpec.getParam("slabs_around")->intVal, slabsAround = slabsAsked > 0 ? slabsAsked : across;
    const int slabsAlong = std::max(mSpec.getParam("slabs_along")->intVal, 1);
    const auto params = pass->getFragmentProgramParameters();
    params->setNamedConstant("laying", Ogre::Vector4(static_cast<float>(across), upright ? 1.0f : 0.0f, mSpec.getParam("mirror")->boolVal ? 1.0f : 0.0f, static_cast<float>(pictures.size())));
    const double shift = mShift.at(beat, in("scroll_around"), true);
    params->setNamedConstant("layingMore", Ogre::Vector4(pick("picture_order"), static_cast<float>(shift - std::floor(shift / kCycle) * kCycle), std::max(in("screen"), 0.0f), static_cast<float>(mSpec.getParam("seed")->intVal % 997)));
    params->setNamedConstant("pictureShapes", shapes);
    params->setNamedConstant("tileSize", Ogre::Vector4(wide, static_cast<float>(mPictureLength), around / static_cast<float>(slabsAround), static_cast<float>(mRing / slabsAlong)));
    const Ogre::Vector4 slabs(static_cast<float>(kind), static_cast<float>(slabsAround), static_cast<float>(slabsAlong), std::clamp(in("gap"), 0.0f, 1.0f));
    const Ogre::Vector4 slabsMore(std::clamp(in("removed"), 0.0f, 1.0f), std::clamp(in("slab_sound"), 0.0f, 1.0f), pick("slab_notes"), static_cast<float>(mSpec.getParam("seed")->intVal % 997));
    for (int t = 0; t < static_cast<int>(mMatter->get()->getNumTechniques()); ++t) {
        const auto each = mMatter->pass(t)->getFragmentProgramParameters();
        each->setNamedConstant("slabs", slabs);
        each->setNamedConstant("slabsMore", slabsMore);
    }
    const auto first = mColor->read(), second = mSecond->read();
    params->setNamedConstant("jointLight", Ogre::Vector4(first.r, first.g, first.b, std::max(in("joints"), 0.0f)));
    const auto darks = mDarks->read(), lights = mLights->read();
    params->setNamedConstant("darkTone", Ogre::Vector4(darks.r, darks.g, darks.b, std::clamp(in("recolor"), 0.0f, 1.0f)));
    params->setNamedConstant("lightTone", Ogre::Vector4(lights.r, lights.g, lights.b, 1.0f));
    const auto& kick = Sound::instance().kick();
    const float length = std::max(in("length"), 1.0f), run = kick.age * static_cast<float>((RootTimeNode::instance() ? RootTimeNode::instance()->getBPM() : 120.0) / 60.0) * length;
    params->setNamedConstant("runLight", Ogre::Vector4(second.r, second.g, second.b, run < length ? std::max(in("runs"), 0.0f) * kick.strength * (1.0f - run / length) : 0.0f));
    const auto seen = static_cast<float>(here / mRing - std::floor(here / mRing / kCycle) * kCycle);        // l'anneau où l'on est
    params->setNamedConstant("runPlace", Ogre::Vector4(seen + run, seen, length, std::max(in("glow"), 0.0f)));
    // En rendu classique, la brume est celle du décor : ses matières la dessinent elles-mêmes.
    const auto mist = mScene->getFogMode();
    params->setNamedConstant("mist", Ogre::Vector4(mist == Ogre::FOG_EXP ? 1.0f : mist == Ogre::FOG_EXP2 ? 2.0f : mist == Ogre::FOG_LINEAR ? 3.0f : 0.0f,
                                                   mScene->getFogDensity(), mScene->getFogStart(), mScene->getFogEnd()));
    params->setNamedConstant("mistColor", mScene->getFogColour());
    const float cascade = mPastOf.empty() ? 0.0f : std::clamp(in("cascade"), -1.0f, 1.0f);
    params->setNamedConstant("past", Ogre::Vector4(static_cast<float>(((mPastAt % kPastCount) + kPastCount) % kPastCount), mPastStep > 0.0 ? cascade / static_cast<float>(mPastStep) : 0.0f,
                                                   static_cast<float>(kPastWide), static_cast<float>(kPastHigh)));
}

void TunnelNode::update() {
    if (!mScene) return;
    const auto degrees = placeAt(*this, "rotation");
    mNode->setPosition(placeAt(*this, "position"));
    mNode->setOrientation(Ogre::Quaternion(Ogre::Degree(degrees.y), Ogre::Vector3::UNIT_Y) * Ogre::Quaternion(Ogre::Degree(degrees.x), Ogre::Vector3::UNIT_X)
                          * Ogre::Quaternion(Ogre::Degree(degrees.z), Ogre::Vector3::UNIT_Z));
    const auto* time = RootTimeNode::instance();
    const double beat = time ? time->getExactBeat() : 0.0;
    mRing = std::max(in("ring"), 1.0f);
    mHere = mPace.at(beat, in("speed")) * mRing;
    takeSection();
    paper(mHere, beat);
    placeRings(mHere, beat);
    mMatter->pass(1)->setDepthFunction(mSpec.getParam("shadow")->boolVal ? Ogre::CMPF_LESS_EQUAL : Ogre::CMPF_ALWAYS_FAIL);
    show(isUserVisible() && isEnabled());
}

void TunnelNode::show(bool shown) { if (mBody) mBody->setVisible(shown); }
void TunnelNode::setEnabled(bool en) { AnimationNode::setEnabled(en); show(en && mUserVisible); }
void TunnelNode::setUserVisible(bool v) { AnimationNode::setUserVisible(v); show(v && mEnabled); }

void TunnelNode::cleanup() {
    if (!mScene) return;
    if (mBody) mBody->detachFromParent();
    mBody.reset();
    mSection.reset();
    mPieces.reset();
    mMatter.reset();
    mPast.release();
    mCopy.release();
    if (mNode) mScene->destroySceneNode(mNode);
    mNode = nullptr;
    mScene = nullptr;
}

} // namespace bbfx
