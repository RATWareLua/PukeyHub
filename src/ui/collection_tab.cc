#include "ui/collection_tab.hh"

#include <algorithm>
#include <format>

#include "story/describe.hh"
#include "ui/art.hh"
#include "ui/widgets.hh"

namespace pukey::ui {
namespace {

struct Cell {
  ImVec2 from;
  ImVec2 to;
};

// Places in a grid of cards, from left to right.
class Grid {
 public:
  Grid(const Skin& skin, int columns, float height)
      : columns_(columns),
        size_{(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * static_cast<float>(columns - 1)) /
                  static_cast<float>(columns),
              skin.px(height)} {}
  Cell next() {
    if (index_++ % columns_ != 0) ImGui::SameLine();
    const ImVec2 at = ImGui::GetCursorScreenPos();
    ImGui::Dummy(size_);
    return {at, {at.x + size_.x, at.y + size_.y}};
  }

 private:
  int columns_;
  ImVec2 size_;
  int index_ = 0;
};

void ending_card(const Context& ui, const story::Node& node, const Cell& cell) {
  const Skin& skin = ui.skin;
  const bool owned = ui.view.state.has_ending(node.ending);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const float border = skin.px(12);
  const ImVec2 picture_to{cell.to.x, cell.to.y - skin.px(58)};
  const bool open = ui.is_open(node);  // revealed or seen before a rollback: the name shows, but it does not count
  const std::string asset = open ? art::ending(node.ending) : std::string(art::kCardBack);
  const ImU32 tint = owned ? IM_COL32_WHITE : open ? IM_COL32(95, 85, 95, 255) : IM_COL32(150, 140, 150, 255);
  if (!skin.cover(draw, asset, {cell.from.x + border, cell.from.y + border}, {picture_to.x - border, picture_to.y - border},
                  tint)) {
    draw.AddRectFilled(cell.from, picture_to, IM_COL32(40, 22, 34, 255));
  }
  skin.picture_frame(draw, cell.from, picture_to, skin.px(28));
  const std::string title = open ? std::string(ui.tr(node.title)) : std::format("{}. ????", node.ending);
  skin.label(draw, Face::kBody, skin.px(20), {cell.from.x + skin.px(10), picture_to.y + skin.px(6)},
             owned ? kind_tint(node.kind) : color::kMuted, title, cell.to.x - cell.from.x - skin.px(20));
}

void draw_endings(const Context& ui) {
  std::vector<const story::Node*> endings;
  for (const story::Node& node : story::nodes()) {
    if (node.ending != 0) endings.push_back(&node);
  }
  std::ranges::sort(endings, {}, &story::Node::ending);
  const auto found = std::ranges::count_if(endings, [&](const auto* node) { return ui.view.state.has_ending(node->ending); });
  ui.skin.section(ui.tr("common.progress", ui.tr("navigator.endings"), found, endings.size()));
  Grid grid(ui.skin, 4, 246);
  for (const story::Node* node : endings) ending_card(ui, *node, grid.next());
}

template <typename Has>
void finds(const Context& ui, i18n::Text title, std::span<const story::Collectible> items, Has has) {
  const Skin& skin = ui.skin;
  int found = 0;
  for (const auto& item : items) found += has(item.id) ? 1 : 0;
  skin.section(ui.tr("common.progress", ui.tr(title), found, items.size()));
  i18n::Text explained;  // neighbours with the same explanation show it once
  for (const auto& item : items) {
    const bool owned = has(item.id);
    ImGui::BeginGroup();
    skin.mark(owned ? Mark::kDone : Mark::kMissing, story::name_of(item, ui.tr));
    ImGui::EndGroup();
    tooltip(ui.tr(item.how));
    if (!owned && item.how != explained) {
      explained = item.how;
      ImGui::Indent(skin.px(34));
      wrapped(ui.tr(item.how), color::kMuted);
      ImGui::Unindent(skin.px(34));
    }
  }
}

void key_pictures(const Context& ui) {
  constexpr ImVec2 kCutFrom{0.17F, 0.24F};  // the picture has empty space around the key
  constexpr ImVec2 kCutTo{0.83F, 1};
  const ImVec2 size{ui.skin.px(88), ui.skin.px(180)};
  const auto key = [&](std::string_view asset, std::string_view id) {
    const ImVec2 at = ImGui::GetCursorScreenPos();
    const ImU32 tint = ui.view.state.has_key(id) ? IM_COL32_WHITE : IM_COL32(0, 0, 0, 150);
    ui.skin.image(*ImGui::GetWindowDrawList(), asset, at, {at.x + size.x, at.y + size.y}, tint, kCutFrom, kCutTo);
    ImGui::Dummy(size);
  };
  key(art::kSilverKey, "KEY_SILVER");
  ImGui::SameLine();
  key(art::kGoldKey, "KEY_GOLD");
  ImGui::SameLine();
  key(art::kGoddessKey, "KEY_GODDESS_FRAGMENT");
}

void draw_finds(const Context& ui) {
  const game::State& state = ui.view.state;
  if (!ImGui::BeginTable("finds", 2, ImGuiTableFlags_SizingStretchSame)) return;
  ImGui::TableNextRow();
  ImGui::TableNextColumn();
  finds(ui, "collection.notes", story::memos(), [&](std::string_view id) { return state.has_tip(id); });
  ImGui::TableNextColumn();
  finds(ui, "collection.paintings", story::paintings(), [&](std::string_view id) { return state.has_painting(id); });
  finds(ui, "collection.keys", story::keys(), [&](std::string_view id) { return state.has_key(id); });
  key_pictures(ui);
  ImGui::EndTable();
}

void trick_card(const Context& ui, const story::Trick& trick, const Cell& cell) {
  const Skin& skin = ui.skin;
  const auto rank = ui.view.state.skill_ranks.find(trick.id);
  const bool owned = rank != ui.view.state.skill_ranks.end();
  const auto in_hand = std::ranges::count(ui.view.state.hand, trick.id);
  ImDrawList& draw = *ImGui::GetWindowDrawList();
  const ImVec2 picture_to{cell.from.x + skin.px(122), cell.from.y + skin.px(216)};
  const std::string asset = owned ? art::trick_card(trick.id, rank->second) : std::string(art::kCardBack);
  skin.card(draw, cell.from, cell.to);
  const ImVec2 inset{skin.px(12), skin.px(12)};
  if (!skin.cover(draw, asset, {cell.from.x + inset.x, cell.from.y + inset.y}, picture_to)) {
    draw.AddRectFilled({cell.from.x + inset.x, cell.from.y + inset.y}, picture_to, IM_COL32(60, 20, 34, 255));
  }
  const float left = picture_to.x + skin.px(14);
  const float room = cell.to.x - left - skin.px(14);
  const std::string_view name = ui.tr(trick.name);
  skin.label(draw, Face::kHeading, skin.px(22), {left, cell.from.y + skin.px(14)}, owned ? skin.accent() : color::kMuted,
             name, room);
  const std::string note = owned ? ui.tr("collection.rank", rank->second, in_hand) : std::string(ui.tr("collection.locked"));
  const float below = cell.from.y + skin.px(18) + skin.measure(Face::kHeading, skin.px(22), name, room).y;
  skin.label(draw, Face::kBody, skin.px(17), {left, below}, color::kGold, note, room);
  skin.label(draw, Face::kBody, skin.px(17), {left, below + skin.px(26)}, color::kMuted, ui.tr(trick.effect), room);
}

void draw_tricks(const Context& ui) {
  ui.skin.section(ui.tr("collection.drunken"));
  Grid grid(ui.skin, 3, 228);
  for (const story::Trick& trick : story::tricks()) trick_card(ui, trick, grid.next());
}

void soul_table(const Context& ui, story::SoulKind kind, i18n::Text title, const char* id) {
  int total = 0;
  int found = 0;
  for (const story::Soul& soul : story::souls()) {
    if (soul.kind != kind) continue;
    ++total;
    found += ui.view.state.soul_count(soul.id) > 0 ? 1 : 0;
  }
  ui.skin.section(ui.tr("common.progress", ui.tr(title), found, total));
  if (!ImGui::BeginTable(id, 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH)) return;
  ImGui::TableSetupColumn(ui.tr.c_str("collection.soul"), ImGuiTableColumnFlags_WidthStretch, 1);
  ImGui::TableSetupColumn(ui.tr.c_str("collection.effect"), ImGuiTableColumnFlags_WidthStretch, 2);
  ImGui::TableSetupColumn(ui.tr.c_str("collection.where"), ImGuiTableColumnFlags_WidthStretch, 1.5F);
  ImGui::TableSetupColumn(ui.tr.c_str("collection.price"), ImGuiTableColumnFlags_WidthFixed, ui.skin.px(60));
  ImGui::TableHeadersRow();
  for (const story::Soul& soul : story::souls()) {
    if (soul.kind != kind) continue;
    const int count = ui.view.state.soul_count(soul.id);
    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    const std::string name = story::name_of(soul, ui.tr);
    ui.skin.mark(count > 0 ? Mark::kDone : Mark::kMissing, count > 1 ? std::format("{} ×{}", name, count) : name);
    ImGui::TableNextColumn();
    wrapped(story::effect_of(soul, ui.tr), color::kMuted);
    ImGui::TableNextColumn();
    wrapped(story::whereabouts_of(soul, ui.tr), color::kMuted);
    ImGui::TableNextColumn();
    text(std::format("{}", soul.price), color::kGold);
  }
  ImGui::EndTable();
}

}  // namespace

void CollectionTab::draw(const Context& ui) {
  constexpr struct {
    i18n::Text label;
    Page page;
  } kPages[] = {{"navigator.endings", Page::kEndings}, {"collection.finds", Page::kFinds},
                {"collection.tricks", Page::kTricks}, {"collection.souls", Page::kSouls}};
  for (const auto& entry : kPages) {
    if (&entry != std::begin(kPages)) ImGui::SameLine();
    if (ui.skin.choice(ui.tr(entry.label), page_ == entry.page, ui.skin.px(190))) page_ = entry.page;
  }
  if (!ui.view.state.loaded) {
    text(ui.tr("collection.start"), color::kWarn);
    return;
  }
  ImGui::PushID(static_cast<int>(page_));  // every page scrolls on its own
  if (ImGui::BeginChild("page")) {
    switch (page_) {
      case Page::kEndings: draw_endings(ui); break;
      case Page::kFinds: draw_finds(ui); break;
      case Page::kTricks: draw_tricks(ui); break;
      case Page::kSouls:
        soul_table(ui, story::SoulKind::kSpecial, "collection.key_souls", "special");
        soul_table(ui, story::SoulKind::kUnique, "collection.unique", "unique");
        soul_table(ui, story::SoulKind::kCommon, "collection.common", "common");
        break;
    }
  }
  ImGui::EndChild();
  ImGui::PopID();
}

}  // namespace pukey::ui
