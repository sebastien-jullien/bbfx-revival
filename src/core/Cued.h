#pragma once

namespace bbfx {

/// Un nœud que la partition lance : un plan de caméra, une animation. `late` : battements écoulés
/// depuis le moment prévu, pour reprendre au bon endroit après un saut dans le morceau.
class Cued {
public:
    virtual ~Cued() = default;
    virtual void cue(double late) = 0;
};

} // namespace bbfx
