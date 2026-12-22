#include "ui/scenes.hh"

#include <algorithm>

#include "story/graph.hh"
#include "story/mood.hh"

namespace pukey::ui {
namespace {

using art::Soul;

constexpr int kHellmouth = 10;
constexpr int kWater = 30;
constexpr int kLucifabsinthe = 50;
constexpr int kAsmoretto = 70;
constexpr int kSatavodka = 80;
constexpr int kMamontreau = 90;
constexpr int kLeviavit = 100;
constexpr int kBeelzebourbon = 110;

constexpr Scene kScenes[] = {
    {.item = art::kPlush, .drift = Drift::kDust, .lines = {"talk.title1", "talk.title2", "talk.title3"}},

    // The main path.
    {.node = "level1", .item = art::kPlush, .bottle = kHellmouth, .drift = Drift::kBubbles, .souls = {Soul::kBlue},
     .lines = {"talk.level1.1", "talk.level1.2", "talk.level1.3"}},
    {.node = "silver", .item = art::kSilverKey, .drift = Drift::kGlints, .souls = {Soul::kSilver},
     .lines = {"talk.silver1", "talk.silver2"}},
    {.node = "level2", .item = art::kSilverKey, .bottle = kAsmoretto, .drift = Drift::kBubbles,
     .souls = {Soul::kLust, Soul::kBlue}, .lines = {"talk.level2.1", "talk.level2.2", "talk.level2.3"}},
    {.node = "gold", .item = art::kGoldKey, .drift = Drift::kGlints, .souls = {Soul::kGold},
     .lines = {"talk.gold1", "talk.gold2"}},
    {.node = "level3", .item = art::kPlush, .bottle = kBeelzebourbon, .drift = Drift::kAsh, .trim = Trim::kDrips,
     .souls = {Soul::kRed, Soul::kBlue}, .lines = {"talk.level3.1", "talk.level3.2", "talk.level3.3"}},
    {.node = "keys", .item = art::kGoldKey, .bottle = kBeelzebourbon, .drift = Drift::kGlints, .souls = {Soul::kGold, Soul::kSilver},
     .lines = {"talk.keys1", "talk.keys2"}},
    {.node = "fork", .item = art::kSkullCoin, .drift = Drift::kCrossroads, .souls = {Soul::kIce, Soul::kRed},
     .lines = {"talk.fork1", "talk.fork2"}},
    {.node = "recall", .item = art::kSpiral, .drift = Drift::kAsh, .trim = Trim::kCracks, .souls = {Soul::kViolet}, .spiral = true,
     .lines = {"talk.recall1", "talk.recall2"}},
    {.node = "level4", .item = art::kGoldKey, .bottle = kSatavodka, .drift = Drift::kEmbers, .trim = Trim::kDrips,
     .souls = {Soul::kOrange, Soul::kRed}, .lines = {"talk.level4.1", "talk.level4.2", "talk.level4.3"}},
    {.node = "final", .item = art::kGoddessKey, .drift = Drift::kPetals, .trim = Trim::kCracks,
     .lines = {"talk.final1", "talk.final2"}},
    {.node = "challenge", .item = art::kSkullCoin, .bottle = kMamontreau, .drift = Drift::kCoins, .souls = {Soul::kYellow, Soul::kOrange},
     .lines = {"talk.challenge1", "talk.challenge2", "talk.challenge3"}},

    // The side paths.
    {.node = "loss", .bottle = kWater, .drift = Drift::kDrops, .trim = Trim::kDrips, .souls = {Soul::kGreen}, .eyes = 1,
     .lines = {"talk.loss1", "talk.loss2", "talk.loss3"}},
    {.node = "cursed", .bottle = kLucifabsinthe, .drift = Drift::kSnow, .trim = Trim::kIcicles, .souls = {Soul::kIce}, .cold_fire = true,
     .lines = {"talk.cursed1", "talk.cursed2", "talk.cursed3"}},
    {.node = "famroom", .item = art::kRoomKey, .drift = Drift::kDust, .souls = {Soul::kViolet},
     .lines = {"talk.famroom1", "talk.famroom2"}},
    {.node = "night", .item = art::kRoomKey, .drift = Drift::kHearts, .souls = {Soul::kViolet, Soul::kLust},
     .lines = {"talk.night1", "talk.night2"}},
    {.node = "back", .item = art::kPlush, .drift = Drift::kBubbles, .souls = {Soul::kBlue}, .lines = {"talk.back1", "talk.back2"}},
    {.node = "kiss", .bottle = kAsmoretto, .drift = Drift::kHearts, .souls = {Soul::kLust},
     .lines = {"talk.kiss1", "talk.kiss2"}},
    {.node = "fragment", .item = art::kGoddessKey, .drift = Drift::kPetals, .souls = {Soul::kIce},
     .lines = {"talk.fragment1", "talk.fragment2"}},
    {.node = "painting1", .item = art::kPlush, .drift = Drift::kDust, .eyes = 3, .lines = {"talk.painting1.1", "talk.painting1.2"}},
    {.node = "painting2", .bottle = kWater, .drift = Drift::kDrops, .eyes = 4, .lines = {"talk.painting2.1", "talk.painting2.2"}},

    // The endings.
    {.node = "ending1", .item = art::kSkullCoin, .drift = Drift::kAsh, .lines = {"talk.ending1.1", "talk.ending1.2"}},
    {.node = "ending2", .bottle = kAsmoretto, .drift = Drift::kHearts, .souls = {Soul::kLust, Soul::kLust}, .spiral = true,
     .lines = {"talk.ending2.1", "talk.ending2.2"}},
    {.node = "ending3", .item = art::kGoldKey, .drift = Drift::kStars, .lines = {"talk.ending3.1", "talk.ending3.2"}},
    {.node = "ending4", .bottle = kLeviavit, .drift = Drift::kSnow, .trim = Trim::kIcicles, .souls = {Soul::kIce, Soul::kIce},
     .cold_fire = true, .lines = {"talk.ending4.1", "talk.ending4.2"}},
    {.node = "ending5", .bottle = kWater, .drift = Drift::kDrops, .spiral = true,
     .lines = {"talk.ending5.1", "talk.ending5.2"}},
    {.node = "ending6", .item = art::kSkullCoin, .drift = Drift::kGlints, .trim = Trim::kCracks, .cold_fire = true,
     .lines = {"talk.ending6.1", "talk.ending6.2"}},
    {.node = "ending7", .item = art::kSkullCoin, .drift = Drift::kAsh, .eyes = 8, .lines = {"talk.ending7.1", "talk.ending7.2"}},
    {.node = "ending8", .bottle = kSatavodka, .drift = Drift::kEmbers, .trim = Trim::kCracks, .souls = {Soul::kOrange, Soul::kRed},
     .lines = {"talk.ending8.1", "talk.ending8.2"}},
    {.node = "ending9", .item = art::kGoddessKey, .drift = Drift::kPetals, .souls = {Soul::kIce},
     .lines = {"talk.ending9.1", "talk.ending9.2"}},
    {.node = "ending10", .item = art::kPlush, .drift = Drift::kHearts, .souls = {Soul::kBlue, Soul::kLust},
     .lines = {"talk.ending10.1", "talk.ending10.2"}},
    {.node = "ending11", .bottle = kMamontreau, .drift = Drift::kCoins, .souls = {Soul::kYellow, Soul::kGold},
     .lines = {"talk.ending11.1", "talk.ending11.2"}},
};

bool is_done(std::string_view node, const game::State& state) {
  const story::Node* found = story::find_node(node);
  return found != nullptr && found->done != nullptr && found->done(state);
}

}  // namespace

std::span<const Scene> scenes() { return kScenes; }

const Scene& scene_of(std::string_view node) {
  const auto found = std::ranges::find(kScenes, node, &Scene::node);
  return found == std::end(kScenes) ? kScenes[0] : *found;
}

const Scene& scene_for(const game::State& state) {
  const story::Mood mood = story::mood_of(state);
  if (mood == story::Mood::kTitle) return kScenes[0];
  if (mood == story::Mood::kCursed) return scene_of("cursed");
  const story::Node* here = story::current_node(state);
  if (here == nullptr) return kScenes[0];
  // The Lustful Soul has no script of its own: its time is from buying it to the Goddess Fragment.
  const bool on_third_level = here->id == "level3" || here->id == "keys";
  if (on_third_level && is_done("kiss", state) && !is_done("fragment", state)) return scene_of("kiss");
  return scene_of(here->id);
}

Mascot mascot_of(const Scene& scene, bool in_battle) {
  if (scene.bottle != 0 && (in_battle || scene.item.empty())) return {art::bottle(scene.bottle), 0.28F, 0.28F, 0.72F, 1};
  std::string asset(scene.item);
  if (scene.item == art::kSilverKey) return {std::move(asset), 0.26F, 0.28F, 0.74F, 1};
  if (scene.item == art::kGoldKey) return {std::move(asset), 0.17F, 0.24F, 0.83F, 1};
  if (scene.item == art::kGoddessKey) return {std::move(asset), 0.18F, 0.25F, 0.82F, 1};
  if (scene.item == art::kSkullCoin) return {std::move(asset), 0.24F, 0.24F, 0.76F, 0.76F};
  return {std::move(asset)};
}

}  // namespace pukey::ui
