#include "story/catalog.hh"

#include <algorithm>

namespace pukey::story {
namespace {

constexpr Collectible kMemos[] = {
    {"Memo000", "note.someone", "note.someone_how"},
    {"Memo010", {}, "note.bar_how"},
    {"Memo020", {}, "note.bar_how"},
    {"Memo030", {}, "note.bar_how"},
    {"Memo040", {}, "note.bar_how"},
    {"Memo050", {}, "note.bar_how"},
    {"Memo060", {}, "note.bar_how"},
    {"Memo070", {}, "note.bar_how"},
    {"Memo080", {}, "note.bar_how"},
    {"Memo090", {}, "note.bar_how"},
    {"Memo100", {}, "note.restroom_how"},
    {"Memo110", {}, "note.bar_how"},
    {"Memo120", {}, "note.drawer_how"},
    {"Memo140", {}, "note.room_how"},
    {"LustSoul", "soul.lust", "note.lust_how"},
    {"PaintingMemo01", "note.triptych1", "note.triptych1_how"},
    {"PaintingMemo02", "note.triptych2", "note.triptych2_how"},
    {"PaintingMemo03", "note.triptych3", "note.triptych3_how"},
};

constexpr Collectible kPaintings[] = {
    {"FamRoomPainting", "painting.room", "painting.room_how"},
    {"ToiletPainting", "painting.restroom", "painting.restroom_how"},
    {"BarPainting", "painting.bar", "painting.bar_how"},
};

constexpr Collectible kKeys[] = {
    {"KEY_SILVER", "key.silver", "key.silver_how"},
    {"KEY_GOLD", "key.gold", "key.gold_how"},
    {"KEY_GODDESS_FRAGMENT", "key.fragment", "key.fragment_how"},
};

template <typename Items, typename Id, typename Field>
auto find(Items items, Id id, Field field) {
  const auto found = std::ranges::find(items, id, field);
  return found == items.end() ? nullptr : &*found;
}

}  // namespace

std::span<const Collectible> memos() { return kMemos; }
std::span<const Collectible> paintings() { return kPaintings; }
std::span<const Collectible> keys() { return kKeys; }

const Soul* find_soul(std::string_view id) { return find(souls(), id, &Soul::id); }
const Trick* find_trick(int id) { return find(tricks(), id, &Trick::id); }

}  // namespace pukey::story
