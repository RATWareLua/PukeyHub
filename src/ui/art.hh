#pragma once
#include <map>
#include <string>
#include <string_view>
#include <vector>

// Pictures of the game itself that the menu uses. They are not a part of the project: the running game provides them.
namespace pukey::ui::art {

inline constexpr std::string_view kLogo = "/Game/Bacchus/Art/UI/Logo/BACCHUS_logo_mihon_EN.BACCHUS_logo_mihon_EN";
inline constexpr std::string_view kPanel = "/Game/Bacchus/Art/UI/Setting/Texture/DialogueBox_sub.DialogueBox_sub";
inline constexpr std::string_view kRow = "/Game/Bacchus/Art/UI/Setting/Texture/zabuton_Normal.zabuton_Normal";
inline constexpr std::string_view kRowHover = "/Game/Bacchus/Art/UI/Setting/Texture/zabuton_Hover.zabuton_Hover";
inline constexpr std::string_view kCheckMark = "/Game/Bacchus/Art/UI/MainGame/BeforeStart/T_CardCheck.T_CardCheck";
inline constexpr std::string_view kArrow = "/Game/Bacchus/Art/UI/GameOver/Triangle_arrow.Triangle_arrow";
inline constexpr std::string_view kObi = "/Game/Bacchus/Art/UI/Daialogue/DialogueBox_Obi_White.DialogueBox_Obi_White";
inline constexpr std::string_view kButton =
    "/Game/Bacchus/Art/UI/Common/Texture/title03_Button_Hovered_.title03_Button_Hovered_";
inline constexpr std::string_view kButtonOutline =
    "/Game/Bacchus/Art/UI/Common/Texture/title03_Button_Normal_.title03_Button_Normal_";
inline constexpr std::string_view kHeadingFrame =
    "/Game/Bacchus/Art/UI/Common/Texture/FRAME_HEADING_NORMAL.FRAME_HEADING_NORMAL";
inline constexpr std::string_view kPictureFrame =
    "/Game/Bacchus/Art/UI/MainGame/RunSkill/T_MainGame_RunSkillFrame.T_MainGame_RunSkillFrame";
inline constexpr std::string_view kStrokeDark =
    "/Game/Bacchus/Art/UI/Daialogue/Bacchus_GUI_06_HandUI_OK-Cancel-01_normal_psd/"
    "Bacchus_GUI_06_HandUI_OK-Cancel-01_normal_Hand_normal_obi_1W_Dup_0."
    "Bacchus_GUI_06_HandUI_OK-Cancel-01_normal_Hand_normal_obi_1W_Dup_0";
inline constexpr std::string_view kStrokeBright =
    "/Game/Bacchus/Art/UI/Daialogue/Bacchus_GUI_06_HandUI_OK-Cancel-02_Focus_psd/"
    "Bacchus_GUI_06_HandUI_OK-Cancel-02_Focus_Hand_focus_obi_1W_Dup_0."
    "Bacchus_GUI_06_HandUI_OK-Cancel-02_Focus_Hand_focus_obi_1W_Dup_0";
inline constexpr std::string_view kCoin =
    "/Game/Bacchus/Art/UI/Daialogue/Bacchus_GUI_10_CoinFlip_psd/Bacchus_GUI_10_CoinFlip_coin_back."
    "Bacchus_GUI_10_CoinFlip_coin_back";
inline constexpr std::string_view kPlush =
    "/Game/Bacchus/Art/Prop/Skill/Texture/GUI_Item_340pxSQ_StuffedAnimal.GUI_Item_340pxSQ_StuffedAnimal";
inline constexpr std::string_view kSilverKey = "/Game/Bacchus/Art/Prop/Key/T_KEY_I_00_SilverKey.T_KEY_I_00_SilverKey";
inline constexpr std::string_view kGoldKey = "/Game/Bacchus/Art/Prop/Key/T_KEY_I_01_GoldKey.T_KEY_I_01_GoldKey";
inline constexpr std::string_view kGoddessKey = "/Game/Bacchus/Art/Prop/Key/T_KEY_I_02_GoddessKey.T_KEY_I_02_GoddessKey";
inline constexpr std::string_view kRoomKey =
    "/Game/Bacchus/Art/Prop/Skill/Texture/GUI_Item_KEY_FAMROOM_KARI.GUI_Item_KEY_FAMROOM_KARI";
inline constexpr std::string_view kSkullCoin =
    "/Game/Bacchus/Art/Prop/CoinFlip/Texture/T_COINFLIP_I_1212/T_COINFLIP_I_TYPEA.T_COINFLIP_I_TYPEA";
inline constexpr std::string_view kCardBack = "/Game/Bacchus/Art/Prop/Card/T_CARD_I_99_Background.T_CARD_I_99_Background";

inline constexpr std::string_view kSpiral =
    "/Game/Bacchus/Art/Effect/TrickEffect/Texture/T_TRICKEFFECT_CONFUSE/T_TRICKEFFECT_CONFUSE_A00."
    "T_TRICKEFFECT_CONFUSE_A00";
inline constexpr std::string_view kFlame =
    "/Game/Bacchus/Art/Effect/Fire/Texture/T_FIRE_A_TYPEB_LOOP/T_FIRE_A_TYPEB_LOOP_0001.T_FIRE_A_TYPEB_LOOP_0001";
inline constexpr std::string_view kGlass =
    "/Game/Bacchus/Art/Prop/Glass/Texture/T_GLASS_A_TYPEA_START/T_GLASS_A_TYPEA_START_0014.T_GLASS_A_TYPEA_START_0014";
// The cursors are plain PNG files in the game folder, see engine::load_picture_file.
inline constexpr std::string_view kCursorArrow = "Slate/Cursors/MouseCursor_Arrow.png";
inline constexpr std::string_view kCursorHand = "Slate/Cursors/MouseCursor_Hand.png";

// The panel spans almost the whole screen, everything else is drawn smaller than its size.
[[nodiscard]] constexpr int largest_side(std::string_view asset) {
  if (asset == kPanel) return 2048;
  for (const std::string_view folder : {"/Prop/Glass/", "/Effect/", "/Prop/CoinFlip/", "/Prop/Key/", "/Prop/Card/", "/Ghost/"}) {
    if (asset.find(folder) != std::string_view::npos) return 512;
  }
  return 1024;
}

// Frames of a tossed coin, in a circle.
inline constexpr int kCoinFrames = 12;
[[nodiscard]] const std::string& coin_frame(int number);

// Souls as the menu of the game itself draws them.
enum class Soul { kNone, kBlue, kSilver, kGold, kViolet, kLust, kRed, kYellow, kGreen, kOrange, kIce };
[[nodiscard]] std::string soul(Soul kind);

// An empty string: the game has no such picture.
[[nodiscard]] std::string ending(int number);
[[nodiscard]] std::string trick_card(int trick, int rank);
[[nodiscard]] std::string bottle(int drink_id);
[[nodiscard]] std::string digit(int value);

// Everything the menu can show at these trick ranks. The pictures of this list are taken in advance.
[[nodiscard]] std::vector<std::string> needed(const std::map<int, int>& skill_ranks);

}  // namespace pukey::ui::art
