#include "MinesweeperFactory.h"
#include "MinesweeperCore.h"

std::shared_ptr<IMinesweeperGame> createMinesweeperGame() {
    return std::make_shared<MinesweeperCore>();
}