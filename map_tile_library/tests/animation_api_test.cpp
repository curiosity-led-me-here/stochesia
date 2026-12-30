#include "entity_animation.h"
#include "map_monitor.h"
#include "pathfinder.h"
#include <cassert>
#include <cmath>
#include <filesystem>
#include <iostream>

using namespace fe_tiles;

// Uses the public API and the actual Cocoa drawing path, but NEVER opens a
// window or starts a menu/event loop. The optional output directory gets PNGs.
int main(int argc, char** argv)
{
    const std::string output = argc > 1 ? argv[1] : "";
    if (!output.empty()) std::filesystem::create_directories(output);
    auto chapter = maps::chapter_1();
    Mapmaker map(chapter);
    for (const std::string name : {"hit", "miss", "critical", "death", "heal", "warp", "rescue", "drop", "transfer", "entrance", "recruit", "trade"})
    {
        Entity actor{}, target{};
        actor.entity_id = 1; actor.location = {4,5}; actor.ogstats.HP = actor.stats.HP = 30;
        target.entity_id = 2; target.location = {5,5}; target.ogstats.HP = 30; target.stats.HP = 4;
        AnimationRenderer renderer;
        renderer.load_map(map);
        auto a = renderer.entity(actor, UnitVisual::Eirika);
        auto b = renderer.entity(target, UnitVisual::Soldier, GuildColor::enemy());
        renderer.sync_units({&actor, &target});
        const auto occupancy = renderer.occupancy();
        MapMonitor::Options options;
        options.width = 822; options.height = 368;
        options.follow_moving_unit = false;
        options.tick_renderer_at_60hz = false;
        MapMonitor monitor(chapter, renderer, options);
        assert(!monitor.is_open());
        if (name == "hit") a.dash(target, 1);
        if (name == "miss") a.miss(target);
        if (name == "critical") a.critical(target, 0);
        if (name == "death") b.death();
        if (name == "heal") b.heal(30);
        if (name == "warp") b.warp({5,5}, {11,6});
        if (name == "rescue") b.rescue_into({4,5});
        if (name == "drop") b.drop_from({4,5}, {5,5});
        if (name == "transfer") b.transfer({4,5}, {5,5});
        if (name == "entrance") b.enter({{-1,4},{0,4},{1,4},{2,4},{3,4},{4,4}});
        if (name == "recruit") b.recruit(GuildColor::player());
        if (name == "trade") a.trade_with(target);
        int frames = 0;
        do
        {
            if (!output.empty() && (frames % 4 == 0 || (name == "death" && frames == 17)))
                monitor.write_frame_png(output + "/" + name + "_" + std::to_string(frames) + ".png");
            if (name == "heal" && frames < 62)
                for (const auto& hp : renderer.health_bars())
                    if (hp.entity_id == 2) assert(hp.displayed_hp == 4);
            renderer.tick_60hz();
            assert(++frames < 300);
            assert(renderer.occupancy() == occupancy);
            assert(target.location == std::vector<int>({5,5}) && target.stats.HP == 4 && target.alive);
        } while (renderer.is_busy());
        if (name == "heal")
            for (const auto& hp : renderer.health_bars())
                if (hp.entity_id == 2) assert(hp.displayed_hp == 30);
        assert(!monitor.is_open());
        std::cout << name << ": " << frames << " frames, no gameplay writes\n";
    }

    // Full native terrain crossfade: caller supplies the new visual recipe.
    // This fixture switches a small patch to another tile FROM THE SAME MAP;
    // it tests the transition, not an invented destroyed-village layout.
    AnimationRenderer renderer;
    renderer.load_map(map);
    MapMonitor::Options options; options.width = 822; options.height = 368;
    MapMonitor monitor(chapter, renderer, options);
    auto changed = chapter;
    for (int y = 4; y < 7; ++y)
        for (int x = 5; x < 8; ++x)
        {
            changed.classes[y][x] = chapter.classes[0][0];
            changed.tiles[y][x] = chapter.tiles[0][0];
        }
    monitor.animate_village_destruction(changed);
    for (int frame = 0; frame < 17; ++frame)
    {
        assert(monitor.is_presenting_map_change());
        if (!output.empty() && frame % 4 == 0)
            monitor.write_frame_png(output + "/terrain_" + std::to_string(frame) + ".png");
        monitor.tick_map_animation();
    }
    assert(!monitor.is_presenting_map_change() && !monitor.is_open());
    assert(map.get_map() == chapter.terrain);
    std::cout << "terrain transition: 17 frames, no gameplay writes\n";

    // Start from a genuinely panned patch rather than the whole small map.
    // The same presentation-only camera transform must work without a window.
    MapMonitor::Options zoom_options = options;
    zoom_options.viewport_columns = 8;
    zoom_options.viewport_rows = 6;
    Entity scout{};
    scout.entity_id = 23;
    scout.location = {11, 7};
    scout.ogstats.HP = scout.stats.HP = 20;
    auto scout_fx = renderer.entity(scout, UnitVisual::Eirika);
    renderer.sync_units({&scout});
    MapMonitor zoom_monitor(chapter, renderer, zoom_options);
    zoom_monitor.set_cursor({11, 7});
    if (!output.empty()) zoom_monitor.write_frame_png(output + "/zoom_0.png");
    zoom_monitor.animate_zoom_out(0.5, 8);
    assert(zoom_monitor.is_zooming() && zoom_monitor.zoom_scale() == 1.0);
    for (int frame = 1; frame <= 8; ++frame)
    {
        zoom_monitor.tick_zoom_animation();
        if (!output.empty() && frame % 4 == 0)
            zoom_monitor.write_frame_png(output + "/zoom_" + std::to_string(frame) + ".png");
    }
    assert(!zoom_monitor.is_zooming() && std::abs(zoom_monitor.zoom_scale() - 0.5) < 0.000001);
    zoom_monitor.animate_zoom_reset(8);
    for (int frame = 0; frame < 8; ++frame) zoom_monitor.tick_zoom_animation();
    assert(!zoom_monitor.is_zooming() && zoom_monitor.zoom_scale() == 1.0);
    assert(!zoom_monitor.is_open() && map.get_map() == chapter.terrain);
    assert(scout.location == std::vector<int>({11, 7}) && scout.stats.HP == 20);
    std::cout << "camera zoom: 8 frames each way, no gameplay writes\n";
}
