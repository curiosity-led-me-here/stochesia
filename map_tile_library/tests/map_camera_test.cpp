#include <cassert>
#include <cmath>
#include <stdexcept>

#include "map_camera.h"

using fe_tiles::detail::MapCamera;
using fe_tiles::detail::MapZoom;

namespace
{
bool close(double left, double right)
{
    return std::abs(left - right) < 0.000001;
}
}

int main()
{
    MapCamera camera;
    camera.configure(30, 20, 15, 10, 2, 0.25);
    assert(camera.visible_columns() == 15);
    assert(camera.visible_rows() == 10);

    // Initial focus centres on the current player and remains map-bounded.
    camera.center_on(15.0, 10.0);
    assert(close(camera.target_x(), 8.0));
    assert(close(camera.target_y(), 5.5));
    camera.snap_to_target();

    // Cursor movement inside the two-tile dead zone does not move the map.
    camera.reveal(10.0, 8.0);
    assert(close(camera.target_x(), 8.0));
    assert(close(camera.target_y(), 5.5));

    // Crossing the right edge advances by one tile over four 60 Hz frames.
    camera.reveal(21.0, 8.0);
    assert(close(camera.target_x(), 9.0));
    assert(camera.tick());
    assert(close(camera.x(), 8.25));
    camera.tick();
    camera.tick();
    camera.tick();
    assert(close(camera.x(), 9.0));
    assert(!camera.tick());

    // Unit following recentres, while all four map boundaries stay clamped.
    camera.center_on(-4.0, -2.0);
    assert(close(camera.target_x(), 0.0));
    assert(close(camera.target_y(), 0.0));
    camera.center_on(100.0, 100.0);
    assert(close(camera.target_x(), 15.0));
    assert(close(camera.target_y(), 10.0));

    // Maps smaller than the FE viewport use their full natural extent.
    camera.configure(8, 6, 15, 10, 2, 0.25);
    assert(camera.visible_columns() == 8);
    assert(camera.visible_rows() == 6);
    camera.center_on(7.0, 5.0);
    assert(close(camera.target_x(), 0.0));
    assert(close(camera.target_y(), 0.0));

    bool rejected_stride = false;
    try
    {
        camera.configure(8, 6, 15, 10, 2, 0.0);
    }
    catch (const std::invalid_argument&)
    {
        rejected_stride = true;
    }
    assert(rejected_stride);

    MapZoom zoom;
    assert(close(zoom.scale(), 1.0) && !zoom.busy());
    zoom.animate_to(0.5, 4);
    assert(zoom.busy());
    assert(zoom.tick() && zoom.scale() < 1.0 && zoom.scale() > 0.5);
    zoom.tick();
    assert(close(zoom.scale(), 0.75));
    zoom.tick();
    assert(zoom.tick() && close(zoom.scale(), 0.5));
    assert(!zoom.busy() && !zoom.tick());

    // A reset may interrupt a partly completed zoom without a scale jump.
    zoom.animate_to(0.25, 8);
    zoom.tick();
    const double interrupted_scale = zoom.scale();
    zoom.animate_to(1.0, 4);
    assert(close(zoom.scale(), interrupted_scale));
    for (int frame = 0; frame < 4; ++frame) zoom.tick();
    assert(close(zoom.scale(), 1.0) && !zoom.busy());

    bool rejected_scale = false;
    try { zoom.animate_to(0.0, 4); }
    catch (const std::invalid_argument&) { rejected_scale = true; }
    assert(rejected_scale);
    bool rejected_duration = false;
    try { zoom.animate_to(0.5, 0); }
    catch (const std::invalid_argument&) { rejected_duration = true; }
    assert(rejected_duration);

    assert(!zoom.handle_key('x'));
    assert(zoom.handle_key('-'));
    assert(zoom.handle_key('-'));
    for (int frame = 0; frame < 12; ++frame) zoom.tick();
    assert(close(zoom.scale(), 0.5));
    assert(zoom.handle_key('='));
    for (int frame = 0; frame < 12; ++frame) zoom.tick();
    assert(close(zoom.scale(), 0.75));
    assert(zoom.handle_key('+'));
    for (int frame = 0; frame < 12; ++frame) zoom.tick();
    assert(close(zoom.scale(), 1.0));

    // Reversing a queued zoom immediately cancels its destination.
    zoom.handle_key('-');
    assert(zoom.busy());
    zoom.handle_key('=');
    assert(!zoom.busy() && close(zoom.scale(), 1.0));
    for (int press = 0; press < 8; ++press) zoom.handle_key('-');
    for (int frame = 0; frame < 12; ++frame) zoom.tick();
    assert(close(zoom.scale(), 0.25));
    zoom.handle_key('-');
    assert(!zoom.busy());
}
