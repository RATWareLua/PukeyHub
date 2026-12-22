#include "ui/art.hh"

#include <algorithm>
#include <array>
#include <format>

namespace pukey::ui::art {
namespace {

std::string asset(std::string_view folder, std::string_view name) { return std::format("/Game/Bacchus/Art/{0}/{1}.{1}", folder, name); }

struct Numbered {
  int id;
  std::string_view name;
};

constexpr Numbered kTricks[] = {
    {1, "00_Check_010"},       {2, "00_Twohand_020"},      {3, "01_Cooldown_030"},  {4, "01_Demonblessing_090"},
    {5, "01_Madnessbell_060"}, {6, "01_Breakthrough_080"}, {7, "01_Doping_110"},    {8, "01_Heavenhell_050"},
    {9, "01_Pukeykiss_070"},   {10, "01_Resetshot_100"},
};

constexpr Numbered kBottles[] = {
    {10, "00_Hellmouth_010"},   {20, "00_Hellquila_020"},     {30, "01_Water_030"},     {40, "01_Hellspiritus_040"},
    {50, "01_Lucifabsinthe_050"}, {60, "01_Belphemead_060"},  {70, "01_Asmoretto_070"}, {80, "01_Satavodka_080"},
    {90, "01_Mamontreau_090"},  {100, "01_Leviavit_100"},     {110, "01_Beelzebourbon_110"}, {120, "01_Astarquila_120"},
};

template <std::size_t Count>
std::string_view name_of(const Numbered (&items)[Count], int id) {
  const auto found = std::ranges::find(items, id, &Numbered::id);
  return found == std::end(items) ? std::string_view{} : found->name;
}

constexpr int kEndings = 11;

}  // namespace

const std::string& coin_frame(int number) {
  static const std::array<std::string, kCoinFrames> frames = [] {
    constexpr std::array<int, kCoinFrames> kNumbers{1, 3, 4, 6, 7, 9, 10, 12, 13, 15, 16, 18};
    std::array<std::string, kCoinFrames> paths;
    for (std::size_t i = 0; i < paths.size(); ++i) {
      paths[i] = asset("Prop/CoinFlip/Texture/T_COINFLIP_A_1212", std::format("T_COINFLIP_A_{:04}", kNumbers[i]));
    }
    return paths;
  }();
  return frames[static_cast<std::size_t>(((number % kCoinFrames) + kCoinFrames) % kCoinFrames)];
}

std::string soul(Soul kind) {
  std::string_view name;
  switch (kind) {
    case Soul::kNone: return {};
    case Soul::kBlue: name = "T_GHOST_A_Menu"; break;
    case Soul::kSilver: name = "T_GHOST_A_00_SilverKey_Menu"; break;
    case Soul::kGold: name = "T_GHOST_A_00_GoldKey_Menu"; break;
    case Soul::kViolet: name = "T_GHOST_A_01_SpecialTrick_050_Menu"; break;
    case Soul::kLust: name = "T_GHOST_A_01_SpecialTrick_070_Menu"; break;
    case Soul::kRed: name = "T_GHOST_A_01_SpecialTrick_080_Menu"; break;
    case Soul::kYellow: name = "T_GHOST_A_01_SpecialTrick_090_Menu"; break;
    case Soul::kGreen: name = "T_GHOST_A_01_SpecialTrick_100_Menu"; break;
    case Soul::kOrange: name = "T_GHOST_A_01_SpecialTrick_110_Menu"; break;
    case Soul::kIce: name = "T_GHOST_A_02_PassiveSpecial_Menu"; break;
  }
  return asset(std::format("Character/Ghost/Texture_Menu/{}", name), std::format("{}_0001", name));
}

std::string ending(int number) {
  if (number < 1 || number > kEndings) return {};
  return asset("UI/Ending/Thumbnail", std::format("T_ENDING_{:03}", (number - 1) * 10));
}

std::string trick_card(int trick, int rank) {
  constexpr int kMaxRank = 4;
  const std::string_view name = name_of(kTricks, trick);
  if (name.empty()) return {};
  return asset("Prop/Card", std::format("T_CARD_I_{}_LEVEL{}", name, std::clamp(rank, 1, kMaxRank)));
}

std::string bottle(int drink_id) {
  const std::string_view name = name_of(kBottles, drink_id);
  return name.empty() ? std::string{} : asset("Prop/Drink/Texture", std::format("T_BOTTLE_I_{}", name));
}

std::string digit(int value) { return asset("UI/Common/Number", std::format("N2_{}_Number_blackborder", value)); }

std::vector<std::string> needed(const std::map<int, int>& skill_ranks) {
  std::vector<std::string> list;
  // The glass goes first: the menu shows with it how long there is to wait.
  for (const std::string_view one :
       {kGlass, kCursorArrow, kCursorHand, kLogo, kPanel, kRow, kRowHover, kCheckMark, kArrow, kObi, kButton, kButtonOutline,
        kHeadingFrame, kPictureFrame, kStrokeDark, kStrokeBright, kCoin, kPlush, kSilverKey, kGoldKey, kGoddessKey, kRoomKey,
        kSkullCoin, kCardBack, kSpiral, kFlame}) {
    list.emplace_back(one);
  }
  for (int i = 0; i < kCoinFrames; ++i) list.push_back(coin_frame(i));
  for (int i = 0; i < 10; ++i) list.push_back(digit(i));
  for (const Numbered& item : kBottles) list.push_back(bottle(item.id));
  for (int i = static_cast<int>(Soul::kBlue); i <= static_cast<int>(Soul::kIce); ++i) list.push_back(soul(static_cast<Soul>(i)));
  for (int i = 1; i <= kEndings; ++i) list.push_back(ending(i));
  for (const auto& [trick, rank] : skill_ranks) {
    if (std::string card = trick_card(trick, rank); !card.empty()) list.push_back(std::move(card));
  }
  return list;
}

}  // namespace pukey::ui::art
