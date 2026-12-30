#pragma once
#include "map_effects.h"
#include "fe8_map_effect_art.h"

namespace fe_tiles
{
// Source-sized, nearest-neighbour-only sprite. x/y are top-left tile units.
// Blend: min(255, source * eva/16 + backdrop * evb/16), only at opaque pixels.
struct EffectStamp
{
    double x, y;
    int width, height, eva = 16, evb = 0;
    vector<uint8_t> rgba;
};

inline EffectStamp effect_stamp(double x, double y, int w, int h,
                                const uint8_t* indices, const uint16_t* palette,
                                int rotation = 0, int eva = 16, int evb = 0)
{
    EffectStamp out{x, y, w, h, eva, evb, vector<uint8_t>(w*h*4, 0)};
    for (int i = 0; i < w*h; ++i)
    {
        if (indices[i] == 0) continue;
        const uint16_t color = palette[(indices[i] + rotation) % 16];
        for (int channel = 0; channel < 3; ++channel)
        {
            const int v = (color >> (5*channel)) & 31;
            out.rgba[4*i+channel] = (v << 3) | (v >> 2);
        }
        out.rgba[4*i+3] = 255;
    }
    return out;
}

inline vector<EffectStamp> map_effect_stamps(const MapEffectFrame& frame)
{
    using namespace effect_art;
    vector<EffectStamp> out;
    const int t = frame.tick;
    if (frame.kind == MapEffectKind::Heal)
    {
        // MapAnimEffectAnimator: one setup frame, 16 blend-in, 30 hold,
        // 16 blend-out. A rotating 16-entry palette animates the fixed image.
        const int local = t - 33;
        if (local < 0 || local >= 62) return out;
        const int ca = local < 16 ? local + 1 : local < 46 ? 16 : 61 - local;
        const uint8_t* art = frame.heal_style == HealStyle::Heal ? heal :
                             frame.heal_style == HealStyle::Mend ? mend : recover;
        out.push_back(effect_stamp(frame.pose.x-1, frame.pose.y-1, 48, 48,
            art, heal_palette, 15-(local/4)%16, ca, std::min(16, 22-ca)));
    }
    else if (frame.kind == MapEffectKind::Warp)
    {
        // WarpFlashy_Loop's literal two-tick lookup table.
        constexpr int lut[] = {0,1,2,3,3,3,3,3,3,3,3,3,3,3,3,4,5,6,7,8,9};
        for (int pass = 0; pass < 2; ++pass)
        {
            const int local = t - (pass == 0 ? 33 : 145);
            if (local < 0 || local >= 42) continue;
            const Cell p = pass == 0 ? frame.origin : frame.destination;
            out.push_back(effect_stamp(p.x-.5, p.y-1.5, 32, 48,
                warp[lut[local/2]], warp_palette, 0, 12, 12));
        }
        // StartStarExplosion/Implosion: sixteen 8x8 OBJ sparks, reverse-cubic
        // radial interpolation and FE8's original fixed-point sine table.
        for (int pass = 0; pass < 2; ++pass)
        {
            const int local = t - (pass == 0 ? 63 : 105);
            const int end = pass == 0 ? 80 : 60;
            if (local < 0 || local > (pass == 0 ? 40 : 55)) continue;
            const int lo = pass == 0 ? 1 : 200, hi = pass == 0 ? 200 : 1;
            const int d = end - local;
            const int radius = hi - d*d*d*(hi-lo)/(end*end*end);
            const Cell p = pass == 0 ? frame.origin : frame.destination;
            for (int i = 0; i < 16; ++i)
            {
                const int angle = ((radius*8 + i*256) >> 4) & 255;
                const int dx = (sine[angle] * (radius+1)) >> 12;
                const int dy = (sine[angle+64] * (radius+1)) >> 12;
                out.push_back(effect_stamp(p.x + (4+dx)/16.0, p.y + (4+dy)/16.0,
                    8, 8, spark, spark_palette));
            }
        }
    }
    return out;
}

inline optional<EffectStamp> miss_effect_stamp(const MissEffect& effect)
{
    if (effect.tick < 0 || effect.tick >= 28) return nullopt;
    // AP anchor is tile centre/bottom (+8,+16); canvas anchor is (40,24).
    return effect_stamp(effect.x-2, effect.y-.5, 80, 32,
        effect_art::miss[effect_art::miss_timeline[effect.tick]], effect_art::miss_palette);
}
}
