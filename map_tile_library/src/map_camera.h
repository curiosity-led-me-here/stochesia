#pragma once

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace fe_tiles::detail
{
// Tile-space camera used by MapMonitor. Keeping it independent of Cocoa makes
// boundary, clamping, and frame-stride behaviour deterministic and testable.
class MapCamera
{
public:
    void configure(int map_columns, int map_rows,
                   int requested_columns, int requested_rows,
                   int edge_padding, double stride_per_frame)
    {
        if (map_columns <= 0 || map_rows <= 0)
        {
            throw std::invalid_argument("Map camera needs positive map dimensions.");
        }
        if (requested_columns <= 0 || requested_rows <= 0)
        {
            throw std::invalid_argument("Map camera viewport dimensions must be positive.");
        }
        if (edge_padding < 0)
        {
            throw std::invalid_argument("Map camera edge padding cannot be negative.");
        }
        if (!std::isfinite(stride_per_frame) || stride_per_frame <= 0.0)
        {
            throw std::invalid_argument("Map camera stride must be a positive finite value.");
        }

        map_columns_ = map_columns;
        map_rows_ = map_rows;
        visible_columns_ = std::min(requested_columns, map_columns);
        visible_rows_ = std::min(requested_rows, map_rows);
        edge_padding_ = edge_padding;
        stride_per_frame_ = stride_per_frame;
        current_x_ = clamp_x(current_x_);
        current_y_ = clamp_y(current_y_);
        target_x_ = clamp_x(target_x_);
        target_y_ = clamp_y(target_y_);
    }

    int visible_columns() const { return visible_columns_; }
    int visible_rows() const { return visible_rows_; }
    double x() const { return current_x_; }
    double y() const { return current_y_; }
    double target_x() const { return target_x_; }
    double target_y() const { return target_y_; }

    // Cursor navigation uses a dead zone. Crossing it moves the target only
    // far enough to reveal the next tile, producing FE-style map scrolling.
    void reveal(double tile_x, double tile_y)
    {
        target_x_ = reveal_axis(
            tile_x, target_x_, visible_columns_, map_columns_
        );
        target_y_ = reveal_axis(
            tile_y, target_y_, visible_rows_, map_rows_
        );
    }

    // A moving unit is stronger than cursor focus and belongs at the centre
    // of the current patch. This works for human and future AI-controlled
    // units because the renderer supplies the active movement pose.
    void center_on(double tile_x, double tile_y)
    {
        target_x_ = clamp_x(
            tile_x - (static_cast<double>(visible_columns_) - 1.0) * 0.5
        );
        target_y_ = clamp_y(
            tile_y - (static_cast<double>(visible_rows_) - 1.0) * 0.5
        );
    }

    void snap_to_target()
    {
        current_x_ = target_x_;
        current_y_ = target_y_;
    }

    bool tick()
    {
        const double previous_x = current_x_;
        const double previous_y = current_y_;
        current_x_ = stride_toward(current_x_, target_x_);
        current_y_ = stride_toward(current_y_, target_y_);
        return current_x_ != previous_x || current_y_ != previous_y;
    }

private:
    int map_columns_ = 1;
    int map_rows_ = 1;
    int visible_columns_ = 1;
    int visible_rows_ = 1;
    int edge_padding_ = 0;
    double stride_per_frame_ = 0.25;
    double current_x_ = 0.0;
    double current_y_ = 0.0;
    double target_x_ = 0.0;
    double target_y_ = 0.0;

    double clamp_x(double value) const
    {
        return std::clamp(
            value, 0.0,
            static_cast<double>(std::max(0, map_columns_ - visible_columns_))
        );
    }

    double clamp_y(double value) const
    {
        return std::clamp(
            value, 0.0,
            static_cast<double>(std::max(0, map_rows_ - visible_rows_))
        );
    }

    double reveal_axis(double focus, double target,
                       int visible, int map_extent) const
    {
        const int padding = std::min(
            edge_padding_, std::max(0, (visible - 1) / 2)
        );
        const double safe_min = target + padding;
        const double safe_max = target + visible - 1 - padding;
        if (focus < safe_min)
        {
            target = focus - padding;
        }
        else if (focus > safe_max)
        {
            target = focus - (visible - 1 - padding);
        }
        return std::clamp(
            target, 0.0,
            static_cast<double>(std::max(0, map_extent - visible))
        );
    }

    double stride_toward(double current, double target) const
    {
        const double delta = target - current;
        if (std::abs(delta) <= stride_per_frame_)
        {
            return target;
        }
        return current + std::copysign(stride_per_frame_, delta);
    }
};

// Presentation-only scale animation. MapCamera keeps owning the pan; the
// frontend applies this scale about that pan's current visible centre.
class MapZoom
{
public:
    double scale() const { return scale_; }
    bool busy() const { return frame_ < duration_; }

    void animate_to(double target, int frames)
    {
        if (!std::isfinite(target) || target <= 0.0 || target > 1.0)
            throw std::invalid_argument("Map zoom scale must be in (0, 1].");
        if (frames <= 0)
            throw std::invalid_argument("Map zoom duration must be positive.");
        start_ = scale_;
        target_ = target;
        duration_ = start_ == target_ ? 0 : frames;
        frame_ = 0;
    }

    bool tick()
    {
        if (!busy()) return false;
        ++frame_;
        const double t = static_cast<double>(frame_) / duration_;
        const double eased = t*t*(3.0 - 2.0*t);
        scale_ = frame_ == duration_ ? target_ : start_ + (target_ - start_)*eased;
        return true;
    }

    // Keyboard zoom levels are deliberately coarser than the free-form API.
    // Use the farther of the current and queued scales so a quick reversal
    // takes effect immediately, while repeated presses still queue steps.
    bool handle_key(char key, int frames = 12)
    {
        constexpr double step = 0.25;
        constexpr double minimum = 0.25;
        if (key == '-')
        {
            const double base = std::min(scale_, target_);
            const double next = std::max(minimum, base - step);
            if (next != target_) animate_to(next, frames);
            return true;
        }
        if (key == '=' || key == '+')
        {
            const double base = std::max(scale_, target_);
            const double next = std::min(1.0, base + step);
            if (next != target_) animate_to(next, frames);
            return true;
        }
        return false;
    }

private:
    double scale_ = 1.0;
    double start_ = 1.0;
    double target_ = 1.0;
    int duration_ = 0;
    int frame_ = 0;
};
}
