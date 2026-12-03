#include "games/game_registry.h"

#include "games/arknights/arknights_game.h"
#include "games/azur_promilia/azur_promilia_game.h"
#include "games/default/default_game.h"
#include "games/endfield/endfield_game.h"
#include "games/game.h"
#include "games/genshin/genshin_game.h"
#include "games/lumin/lumin_game.h"
#include "games/nikke/nikke_game.h"
#include "games/star_rail/star_rail_game.h"
#include "games/zzz/zzz_game.h"
#include "utils/platform_utils.h"

namespace unideskinput {

namespace {

Game* current_game_ = nullptr;

}  // namespace

Game* GameRegistry::GetCurrentGame() {
  return current_game_;
}

std::unique_ptr<Game> GameRegistry::CreateCurrentGame() {
  const std::string bundle_id = PlatformUtils::GetBundleIdentifier();
  const char* id = bundle_id.c_str();

  std::unique_ptr<Game> game;
  if (EndfieldGame::MatchesBundleId(id)) {
    game = std::make_unique<EndfieldGame>();
  } else if (NikkeGame::MatchesBundleId(id)) {
    game = std::make_unique<NikkeGame>();
  } else if (ArknightsGame::MatchesBundleId(id)) {
    game = std::make_unique<ArknightsGame>();
  } else if (ZZZGame::MatchesBundleId(id)) {
    game = std::make_unique<ZZZGame>();
  } else if (StarRailGame::MatchesBundleId(id)) {
    game = std::make_unique<StarRailGame>();
  } else if (GenshinGame::MatchesBundleId(id)) {
    game = std::make_unique<GenshinGame>();
  } else if (LuminGame::MatchesBundleId(id)) {
    game = std::make_unique<LuminGame>();
  } else if (AzurPromiliaGame::MatchesBundleId(id)) {
    game = std::make_unique<AzurPromiliaGame>();
  } else {
    game = std::make_unique<DefaultGame>();
  }

  current_game_ = game.get();
  return game;
}

}  // namespace unideskinput
