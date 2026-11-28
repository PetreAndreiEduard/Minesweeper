#pragma once
#include "IMinesweeperGame.h"
#include "MinesweeperSubject.h"
#include <memory>
#include <random>
#include <utility>
#include <vector>

class MinesweeperCore : public IMinesweeperGame, protected MinesweeperSubject {
public:
    explicit MinesweeperCore(unsigned int seed = std::random_device{}());

    void startNewGame(Difficulty difficulty) override;
    void revealCell(int row, int col) override;
    void toggleFlag(int row, int col) override;
    void addObserver(std::shared_ptr<IMinesweeperObserver> observer) override;
    void removeObserver(std::shared_ptr<IMinesweeperObserver> observer) override;

    void startCustomGame(int rows, int cols, int mineCount);
    void setMines(const std::vector<std::pair<int, int>>& mines);

    int getRows() const override { return m_rows; }
    int getCols() const override { return m_cols; }
    int getMineCount() const override { return m_mineCount; }
    int getFlagCount() const override { return m_flagCount; }
    GameState getGameState() const override { return m_state; }

    CellState getCellState(int row, int col) const override;
    bool isMine(int row, int col) const override;

    int getAdjacentMines(int row, int col) const;

private:
    struct Cell {
        bool isMine = false;
        CellState state = CellState::Hidden;
        int adjacentMines = 0;
    };

    using Position = std::pair<int, int>;

    bool inBounds(int row, int col) const;
    bool canPlayCell(int row, int col) const;
    std::vector<Position> neighborsOf(int row, int col) const;
    void changeGameState(GameState newState);
    void placeMines(int safeRow, int safeCol);
    void computeAdjacentCounts();
    void floodReveal(int row, int col);

    std::vector<std::vector<Cell>> m_board;
    int m_rows = 0;
    int m_cols = 0;
    int m_mineCount = 0;
    int m_flagCount = 0;
    int m_revealedCount = 0;
    bool m_minesPlaced = false;
    GameState m_state = GameState::Ongoing;

    std::mt19937 m_rng;
};