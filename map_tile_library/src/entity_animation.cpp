#include "entity_animation.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_set>

#include "pathfinder.h"
using namespace std;

namespace fe_tiles
{
EntityAnimation::EntityAnimation(AnimationRenderer& renderer, Entity& entity)
    : renderer_(&renderer), entity_(&entity)
{
}

bool EntityAnimation::move(const vector<vector<int>>& coords)
{
    return renderer_->control().begin_move(*entity_, coords);
}

bool EntityAnimation::play_committed_move(const vector<vector<int>>& coords)
{
    return renderer_->control().begin_committed_move(*entity_, coords);
}

void EntityAnimation::paint_blue(const RenderGrid& path)
{
    renderer_->require_dimensions(path, "Blue path");
    renderer_->blue_ = path;
    renderer_->apply_paint();
}

void EntityAnimation::paint_red(const RenderGrid& path)
{
    renderer_->require_dimensions(path, "Red path");
    renderer_->red_ = path;
    renderer_->apply_paint();
}

void EntityAnimation::paint_blue()
{
    paint_blue(entity_->path);
}

void EntityAnimation::paint_red()
{
    paint_red(entity_->attack_range);
}

void EntityAnimation::clear_paint()
{
    renderer_->clear_paint();
}

void EntityAnimation::turn_greyscale(bool enabled)
{
    renderer_->set_turn_greyscale(entity_->entity_id, enabled);
}

bool EntityAnimation::is_turn_greyscale() const
{
    return renderer_->turn_greyscale_enabled(entity_->entity_id);
}

void EntityAnimation::dash(Entity& target)
{
    renderer_->control().begin_strike(*entity_, target, StrikeOutcome::Hit);
}

void EntityAnimation::dash(Entity& target,
                            int target_hp_after)
{
    renderer_->strike_with_health(*entity_, target, StrikeOutcome::Hit, target_hp_after);
}

void EntityAnimation::critical(Entity& target,
                                int target_hp_after)
{
    renderer_->strike_with_health(*entity_, target, StrikeOutcome::Critical, target_hp_after);
}

void EntityAnimation::miss(Entity& target)
{
    renderer_->control().begin_strike(*entity_, target, StrikeOutcome::Miss);
}

void EntityAnimation::wait(Entity& target)
{
    renderer_->control().begin_strike(*entity_, target, StrikeOutcome::Wait);
}

void EntityAnimation::death()
{
    renderer_->control().begin_death(*entity_);
}

void EntityAnimation::heal(int hp_after, HealStyle style)
{
    if (renderer_->health_.find(entity_->entity_id) == renderer_->health_.end())
        throw logic_error("Sync units before starting a healing animation.");
    renderer_->control().begin_heal(*entity_, style);
    renderer_->staged_heal_hp_[entity_->entity_id] = hp_after;
}

void EntityAnimation::warp(Cell from, Cell destination)
{
    renderer_->control().begin_warp(*entity_, from, destination);
}

void EntityAnimation::rescue_into(Cell carrier, optional<UnitVisual> visual)
{
    if (entity_->location.size() != 2) throw invalid_argument("Rescued unit needs {x,y} location.");
    renderer_->control().begin_effect_route(*entity_, MapEffectKind::Rescue,
        {{entity_->location[0], entity_->location[1]}, carrier}, visual);
}

void EntityAnimation::drop_from(Cell carrier, Cell destination, optional<UnitVisual> visual)
{
    renderer_->control().begin_effect_route(*entity_, MapEffectKind::Drop, {carrier, destination}, visual);
}

void EntityAnimation::transfer(Cell from, Cell to, optional<UnitVisual> visual)
{
    renderer_->control().begin_effect_route(*entity_, MapEffectKind::Transfer, {from, to}, visual);
}

void EntityAnimation::enter(const vector<Cell>& route)
{
    renderer_->control().begin_effect_route(*entity_, MapEffectKind::Reinforcement, route);
}

void EntityAnimation::recruit(GuildColor color) { renderer_->control().begin_recruitment(*entity_, color); }
void EntityAnimation::trade_with(Entity& partner) { renderer_->control().begin_trade(*entity_, partner); }

Entity& EntityAnimation::entity() const
{
    return *entity_;
}

void AnimationRenderer::load_map(Mapmaker& map)
{
    terrain_ = map.get_map();
    if (terrain_.empty() || terrain_.front().empty())
    {
        throw invalid_argument("load_map(): Mapmaker returned an empty map.");
    }
    const size_t columns = terrain_.front().size();
    for (const RenderGrid::value_type& row : terrain_)
    {
        if (row.size() != columns)
        {
            throw invalid_argument("load_map(): Mapmaker map must be rectangular.");
        }
    }

    blue_.assign(terrain_.size(), vector<int>(columns, -1));
    red_.assign(terrain_.size(), vector<int>(columns, 0));
    control_ = make_unique<LogicRenderControl>(
        static_cast<int>(terrain_.size()), static_cast<int>(columns)
    );
}

bool AnimationRenderer::has_map() const
{
    return control_ != nullptr;
}

const RenderGrid& AnimationRenderer::terrain_ids() const
{
    if (!has_map())
    {
        throw logic_error("Call load_map(map) before reading terrain IDs.");
    }
    return terrain_;
}

EntityAnimation AnimationRenderer::entity(Entity& unit, UnitVisual visual, GuildColor color)
{
    if (unit.group != nullptr)
    {
        const auto guild_color = guild_colours_.find(unit.group->guild_id);
        if (guild_color != guild_colours_.end())
        {
            color = guild_color->second;
        }
    }
    control().bind(unit, visual, color);
    return EntityAnimation(*this, unit);
}

EntityAnimation AnimationRenderer::entity_for_fe8_class(Entity& unit,
                                                         int fe8_class_id,
                                                         GuildColor color)
{
    const optional<UnitVisual> visual = unit_visual_for_class(fe8_class_id);
    if (!visual.has_value())
    {
        throw invalid_argument(
            "No literal FE8 map-unit visual exists for class ID "
            + to_string(fe8_class_id) + "."
        );
    }
    return entity(unit, *visual, color);
}

void AnimationRenderer::set_guild_color(const Guild& guild, GuildColor color)
{
    if (guild.guild_id == 0)
    {
        throw invalid_argument("Guild ID zero is reserved and cannot receive a renderer colour.");
    }
    guild_colours_[guild.guild_id] = color;
}

void AnimationRenderer::set_guild_color(const Guild& guild, uint32_t rgb_code)
{
    set_guild_color(guild, GuildColor::custom(rgb_code));
}

GuildColor AnimationRenderer::guild_color(int guild_id) const
{
    const auto found = guild_colours_.find(guild_id);
    return found != guild_colours_.end() ? found->second : GuildColor::player();
}

void AnimationRenderer::sync_units(const vector<Entity*>& live_entities)
{
    if (is_busy()) throw logic_error("Wait for the animation before syncing live units.");
    unordered_set<int> still_present;
    for (Entity* entity : live_entities)
    {
        if (entity == nullptr || !entity->alive)
        {
            continue;
        }

        const int maximum_hp = max(1, entity->ogstats.HP);
        const int current_hp = clamp(entity->stats.HP, 0, maximum_hp);
        still_present.insert(entity->entity_id);

        const auto existing = health_.find(entity->entity_id);
        if (existing == health_.end())
        {
            // First sighting has no prior value to animate from.
            health_.emplace(entity->entity_id, HealthState{
                static_cast<double>(current_hp), current_hp, maximum_hp
            });
        }
        else
        {
            existing->second.current_hp = current_hp;
            existing->second.maximum_hp = maximum_hp;
        }
    }

    for (auto it = health_.begin(); it != health_.end();)
    {
        if (still_present.find(it->first) == still_present.end())
        {
            it = health_.erase(it);
        }
        else
        {
            ++it;
        }
    }

    // This is presentation state only. Do not retain an acted appearance for
    // an entity your game has removed from the live scene.
    for (auto it = turn_greyscale_ids_.begin(); it != turn_greyscale_ids_.end();)
    {
        if (still_present.find(*it) == still_present.end())
        {
            it = turn_greyscale_ids_.erase(it);
        }
        else
        {
            ++it;
        }
    }

    control().sync_units(live_entities);
}

void AnimationRenderer::tick_60hz(bool advance_combat)
{
    const bool had_hit_effect = control().hit_effect().has_value();
    const bool hp_changing = any_of(health_.begin(), health_.end(), [](const auto& entry) {
        return entry.second.displayed_hp != entry.second.current_hp;
    });
    control().tick_60hz(advance_combat, hp_changing);
    const auto& effect = control().map_effect();
    if (effect && effect->kind == MapEffectKind::Heal && effect->tick >= 62)
    {
        const int id = effect->pose.entity_id;
        const auto staged = staged_heal_hp_.find(id);
        const auto health = health_.find(id);
        if (staged != staged_heal_hp_.end() && health != health_.end())
        {
            health->second.current_hp = clamp(staged->second, 0, health->second.maximum_hp);
            staged_heal_hp_.erase(staged);
        }
    }

    // battle() has already committed the logical HP result. Release its
    // visual HP target only on FE8's impact frame, not when the round begins.
    if (advance_combat && !had_hit_effect && control().hit_effect().has_value())
    {
        const int target_id = control().hit_effect()->pose.entity_id;
        const auto staged = staged_impact_hp_.find(target_id);
        const auto health = health_.find(target_id);
        if (staged != staged_impact_hp_.end() && health != health_.end())
        {
            health->second.current_hp = clamp(
                staged->second, 0, health->second.maximum_hp
            );
            staged_impact_hp_.erase(staged);
        }
    }

    const bool advance_health = advance_combat || !control().is_busy();
    if (!advance_health)
    {
        return;
    }
    for (auto& [entity_id, health] : health_)
    {
        (void)entity_id;
        const double target = static_cast<double>(health.current_hp);
        if (health.displayed_hp > target)
        {
            health.displayed_hp = max(target, health.displayed_hp - 1.0);
        }
        else if (health.displayed_hp < target)
        {
            health.displayed_hp = min(target, health.displayed_hp + 1.0);
        }
    }
}

bool AnimationRenderer::is_busy() const
{
    return control().is_busy();
}

bool AnimationRenderer::is_moving() const
{
    return control().is_moving();
}

optional<UnitPose> AnimationRenderer::moving_unit_pose() const
{
    return control().moving_unit_pose();
}

bool AnimationRenderer::is_presenting_combat() const
{
    return control().is_presenting_attack();
}

optional<CompletedMove> AnimationRenderer::take_completed_move()
{
    return control().take_completed_move();
}

const RenderGrid& AnimationRenderer::blue_tiles() const
{
    return control().movement_overlay();
}

const RenderGrid& AnimationRenderer::red_tiles() const
{
    return control().attack_overlay();
}

void AnimationRenderer::clear_paint()
{
    for (vector<int>& row : blue_)
    {
        fill(row.begin(), row.end(), -1);
    }
    for (vector<int>& row : red_)
    {
        fill(row.begin(), row.end(), 0);
    }
    apply_paint();
}

const OccupancyGrid& AnimationRenderer::occupancy() const
{
    return control().occupancy();
}

vector<UnitPose> AnimationRenderer::unit_poses() const
{
    return control().visible_unit_poses();
}

vector<HealthBar> AnimationRenderer::health_bars() const
{
    vector<HealthBar> result;
    unordered_set<int> dying_ids;
    for (const DeathEffect& effect : death_effects())
    {
        dying_ids.insert(effect.pose.entity_id);
    }

    for (const UnitPose& pose : unit_poses())
    {
        // Death is explicitly queued by the caller after its combat rounds.
        // Health bars are not part of the fading sprite.
        if (dying_ids.find(pose.entity_id) != dying_ids.end())
        {
            continue;
        }
        const auto found = health_.find(pose.entity_id);
        if (found == health_.end())
        {
            continue;
        }
        const HealthState& health = found->second;
        result.push_back(HealthBar{
            pose.entity_id,
            pose.visual,
            pose.color,
            pose.sheet_cell,
            pose.x,
            pose.y,
            health.displayed_hp,
            health.current_hp,
            health.maximum_hp
        });
    }
    return result;
}

const optional<MissEffect>& AnimationRenderer::miss_effect() const
{
    return control().miss_effect();
}

const optional<HitEffect>& AnimationRenderer::hit_effect() const
{
    return control().hit_effect();
}

const vector<DeathEffect>& AnimationRenderer::death_effects() const
{
    return control().death_effects();
}

const optional<MapEffectFrame>& AnimationRenderer::map_effect() const { return control().map_effect(); }
optional<CompletedMapEffect> AnimationRenderer::take_completed_effect() { return control().take_completed_effect(); }

bool AnimationRenderer::turn_greyscale_enabled(int entity_id) const
{
    return turn_greyscale_ids_.find(entity_id) != turn_greyscale_ids_.end();
}

LogicRenderControl& AnimationRenderer::control()
{
    if (control_ == nullptr)
    {
        throw logic_error("Call load_map(map) before using animations.");
    }
    return *control_;
}

const LogicRenderControl& AnimationRenderer::control() const
{
    if (control_ == nullptr)
    {
        throw logic_error("Call load_map(map) before using animations.");
    }
    return *control_;
}

void AnimationRenderer::stage_health_at_impact(const Entity& target, int hp_after)
{
    const auto health = health_.find(target.entity_id);
    if (health == health_.end())
    {
        throw logic_error(
            "Call sync_units() before resolving a battle so the renderer can preserve pre-hit HP."
        );
    }
    staged_impact_hp_[target.entity_id] = clamp(
        hp_after, 0, health->second.maximum_hp
    );
}

void AnimationRenderer::strike_with_health(const Entity& actor, const Entity& target,
                                          StrikeOutcome outcome, int hp_after)
{
    if (health_.find(target.entity_id) == health_.end())
        throw logic_error("Sync units before resolving a strike so pre-hit HP is available.");
    control().begin_strike(actor, target, outcome);
    // Only stage HP if the presentation was actually accepted.
    stage_health_at_impact(target, hp_after);
}

void AnimationRenderer::set_turn_greyscale(int entity_id, bool enabled)
{
    if (enabled)
    {
        turn_greyscale_ids_.insert(entity_id);
    }
    else
    {
        turn_greyscale_ids_.erase(entity_id);
    }
}

void AnimationRenderer::require_dimensions(const RenderGrid& grid, const char* name) const
{
    if (grid.size() != terrain_.size())
    {
        throw invalid_argument(string(name) + " height does not match loaded map.");
    }
    for (size_t y = 0; y < grid.size(); ++y)
    {
        if (grid[y].size() != terrain_[y].size())
        {
            throw invalid_argument(string(name) + " width does not match loaded map.");
        }
    }
}

void AnimationRenderer::apply_paint()
{
    control().show_action_state(blue_, red_);
}
}
