#include "Game.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "BitmapFont.h"
#include "Config.h"
#include "GameUILayout.h"
#include "GameRenderHelpers.h"
#include "GameRenderStyle.h"
#include "GameRenderWorldHelpers.h"
#include "SkinRuntime.h"
#include "TypeChart.h"

using namespace game_internal;

// UI render passes are split across GameRenderMenus.cpp, GameRenderHud.cpp, and GameRenderOverlays.cpp.
