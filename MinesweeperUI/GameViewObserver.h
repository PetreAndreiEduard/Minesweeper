#pragma once

#include "IMinesweeperObserver.h"

class GameView;

class GameViewObserver : public IMinesweeperObserver {
public:
    explicit GameViewObserver(GameView* view) : m_view(view) {}

    void onCellRevealed(int row, int col, int adjacentMines) override;
    void onCellFlagChanged(int row, int col, bool isFlagged) override;
    void onGameStateChanged(GameState state) override;

private:
    GameView* m_view;
};