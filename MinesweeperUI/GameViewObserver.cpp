#include "GameViewObserver.h"
#include "GameView.h"

void GameViewObserver::onCellRevealed(int row, int col, int adjacentMines) {
    m_view->cellRevealed(row, col, adjacentMines);
}

void GameViewObserver::onCellFlagChanged(int, int, bool) {
    m_view->flagChanged();
}

void GameViewObserver::onGameStateChanged(GameState state) {
    m_view->gameStateChanged(state);
}