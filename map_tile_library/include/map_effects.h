#pragma once

#include "occupancy_overlay.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace fe_tiles
{
enum class MapEffectKind { Heal, Warp, Rescue, Drop, Transfer, Reinforcement, Recruitment, Trade };
enum class HealStyle { Heal, Mend, Recover };

struct CompletedMapEffect
{
    MapEffectKind kind;
    int entity_id;
    Cell destination;
};

struct MapEffectFrame
{
    MapEffectKind kind;
    UnitPose pose;
    Cell origin;
    Cell destination;
    int tick = 0;
    bool visible = true;
    double white = 0;
    HealStyle heal_style = HealStyle::Heal;
};

// One presentation transaction. Inputs are already-approved outcomes; this
// class knows nothing about units' HP, allegiance, inventory or occupancy.
// A settled override prevents a unit snapping back before the caller syncs.
// Frame 0 is the first drawable frame; tick() advances exactly one FE frame.
class MapEffectPresentation
{
public:
    bool busy() const { return active_; }
    const optional<MapEffectFrame>& frame() const { return frame_; }
    optional<CompletedMapEffect> take_completed()
    {
        auto out = completed_;
        completed_.reset();
        return out;
    }
    void clear_settled()
    {
        if (active_) throw logic_error("Wait for the map effect before syncing units.");
        frame_.reset();
    }
    void heal(UnitPose pose, HealStyle style)
    {
        start(MapEffectKind::Heal, pose, cell(pose), cell(pose));
        frame_->heal_style = style;
        duration_ = 133;
    }
    void warp(UnitPose pose, Cell from, Cell to)
    {
        start(MapEffectKind::Warp, pose, from, to);
        duration_ = 212;
    }
    void route(MapEffectKind kind, UnitPose pose, const vector<Cell>& cells)
    {
        if (kind != MapEffectKind::Rescue && kind != MapEffectKind::Drop &&
            kind != MapEffectKind::Transfer && kind != MapEffectKind::Reinforcement)
            throw invalid_argument("Not a route effect.");
        if (cells.size() < 2) throw invalid_argument("An entrance/transfer needs at least two cells.");
        for (size_t i = 1; i < cells.size(); ++i)
            if (abs(cells[i].x - cells[i-1].x) + abs(cells[i].y - cells[i-1].y) != 1)
                throw invalid_argument("Effect route must be cardinally adjacent.");
        if (kind != MapEffectKind::Reinforcement && cells.size() != 2)
            throw invalid_argument("FE8 rescue/drop/transfer moves one tile.");
        start(kind, pose, cells.front(), cells.back());
        route_ = cells;
        duration_ = static_cast<int>(cells.size() - 1) * 8;
        sample_route();
    }
    void recruit(UnitPose pose, GuildColor color)
    {
        start(MapEffectKind::Recruitment, pose, cell(pose), cell(pose));
        frame_->pose.color = color; // UnitChangeFaction: immediate palette switch.
        finish();
    }
    void trade(UnitPose pose)
    {
        start(MapEffectKind::Trade, pose, cell(pose), cell(pose));
        finish(); // FE8 has a trade MENU, not a map particle animation.
        frame_.reset();
    }
    void tick(bool hp_changing = false)
    {
        if (!active_) return;
        // The script waits for HP, but the independently running heal artwork
        // still finishes its fade. Delay completion, not the visual clock.
        if (frame_->kind == MapEffectKind::Heal && frame_->tick - hold_ticks_ == 92 && hp_changing)
            ++hold_ticks_;
        ++frame_->tick;
        if (frame_->kind == MapEffectKind::Warp)
        {
            // ProcScr_SpellAssocWarp: 2+30 lead-in; 10 flash; 20 fade;
            // 2 explosion; 8 hidden; 30+2 camera; 40 implosion; 10 reveal.
            const int t = frame_->tick;
            const Cell position = t < 72 ? frame_->origin : frame_->destination;
            frame_->pose.x = position.x;
            frame_->pose.y = position.y;
            frame_->visible = t < 64 || t >= 154;
            frame_->white = t >= 42 && t < 64 ? std::clamp((t - 42) / 8.0, 0.0, 1.0)
                : t >= 154 && t < 162 ? (162 - t) / 8.0 : 0.0;
        }
        else if (!route_.empty()) sample_route();
        if (frame_->tick >= duration_ + hold_ticks_) finish();
    }

private:
    optional<MapEffectFrame> frame_;
    optional<CompletedMapEffect> completed_;
    vector<Cell> route_;
    bool active_ = false;
    int duration_ = 0;
    int hold_ticks_ = 0;
    static Cell cell(const UnitPose& pose) { return {static_cast<int>(pose.x), static_cast<int>(pose.y)}; }
    void start(MapEffectKind kind, UnitPose pose, Cell from, Cell to)
    {
        if (active_) throw logic_error("A map effect is already active.");
        if (pose.entity_id <= 0) throw invalid_argument("Map effects need a positive entity ID.");
        pose.x = from.x; pose.y = from.y;
        frame_ = MapEffectFrame{kind, pose, from, to};
        completed_.reset();
        route_.clear();
        hold_ticks_ = 0;
        active_ = true;
    }
    void sample_route()
    {
        const int t = std::min(frame_->tick, duration_);
        const size_t segment = std::min(static_cast<size_t>(t / 8), route_.size() - 2);
        const Cell a = route_[segment], b = route_[segment+1];
        const double phase = (t - static_cast<int>(segment) * 8) / 8.0;
        frame_->pose.x = a.x + (b.x - a.x) * phase;
        frame_->pose.y = a.y + (b.y - a.y) * phase;
        const int direction = b.x < a.x ? 0 : b.x > a.x ? 1 : b.y > a.y ? 2 : 3;
        const auto* program = map_unit_motion_program(frame_->pose.visual, direction);
        int entry = 0, remaining = t % 38;
        if (program && !program->steps.empty())
        {
            int period = 0;
            for (const auto& step : program->steps) period += step.ticks;
            remaining = t % std::max(1, period);
            for (const auto& step : program->steps)
            {
                entry = step.frame % 4;
                if (remaining < step.ticks) break;
                remaining -= step.ticks;
            }
        }
        frame_->pose.sheet_cell = (direction < 2 ? 0 : direction == 2 ? 4 : 8) + entry;
        frame_->pose.flip_x = direction == 1;
    }
    void finish()
    {
        active_ = false;
        frame_->pose.x = frame_->destination.x;
        frame_->pose.y = frame_->destination.y;
        if (frame_->kind == MapEffectKind::Rescue || frame_->kind == MapEffectKind::Transfer)
            frame_->visible = false;
        completed_ = CompletedMapEffect{frame_->kind, frame_->pose.entity_id, frame_->destination};
    }
};
}
