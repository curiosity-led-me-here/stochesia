#pragma once

#include <vector>
#include <utility>

namespace browser {
struct TileChange {
    int x, y, visual_id;
};

// The caller supplies replacement art IDs. No gameplay terrain is changed.
class TerrainTransition {
public:
    void begin(std::vector<TileChange> replacements)
    {
        changes_ = std::move(replacements);
        frame_ = changes_.empty() ? -1 : 0;
    }

    void tick()
    {
        if (busy()) ++frame_;
    }

    bool busy() const { return frame_ >= 0 && frame_ < 16; }
    int frame() const { return frame_; }
    double opacity() const { return frame_ < 0 ? 0.0 : frame_ / 16.0; }
    const std::vector<TileChange>& changes() const { return changes_; }

private:
    int frame_ = -1;
    std::vector<TileChange> changes_;
};
}
