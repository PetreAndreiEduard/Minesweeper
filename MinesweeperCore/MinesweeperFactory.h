#pragma once
#include "IMinesweeperGame.h"
#include <memory>

std::shared_ptr<IMinesweeperGame> createMinesweeperGame();