#include "MinesweeperCore.h"
#include <algorithm>
#include <cstdlib>
#include <queue>
#include <stdexcept>

MinesweeperCore::MinesweeperCore(unsigned int seed) : m_rng(seed) {}

void MinesweeperCore::startNewGame(Difficulty difficulty) {
    switch (difficulty) {
    case Difficulty::Beginner:     startCustomGame(9, 9, 10);   break;
    case Difficulty::Intermediate: startCustomGame(16, 16, 40); break;
    case Difficulty::Expert:       startCustomGame(16, 30, 99); break;
    }
}

void MinesweeperCore::startCustomGame(int rows, int cols, int mineCount) {
    if (rows <= 0 || cols <= 0 || mineCount < 0 || mineCount >= rows * cols) {
        throw std::invalid_argument("Invalid board parameters");
    }

    m_rows = rows;
    m_cols = cols;
    m_mineCount = mineCount;
    m_board.assign(rows, std::vector<Cell>(cols));
    m_flagCount = 0;
    m_revealedCount = 0;
    m_minesPlaced = false;

    changeGameState(GameState::Ongoing);
}

void MinesweeperCore::setMines(const std::vector<Position>& mines) {
    for (auto& row : m_board)
        for (auto& cell : row)
            cell.isMine = false;

    int count = 0;
    for (const auto& [r, c] : mines) {
        if (inBounds(r, c) && !m_board[r][c].isMine) {
            m_board[r][c].isMine = true;
            ++count;
        }
    }
    m_mineCount = count;
    computeAdjacentCounts();
    m_minesPlaced = true;
}

void MinesweeperCore::revealCell(int row, int col) {
    if (!canPlayCell(row, col)) return;

    Cell& cell = m_board[row][col];
    if (cell.state != CellState::Hidden) return;

    if (!m_minesPlaced) {
        placeMines(row, col);
    }

    if (cell.isMine) {
        changeGameState(GameState::Lost);
        return;
    }

    floodReveal(row, col);

    if (m_revealedCount == m_rows * m_cols - m_mineCount) {
        changeGameState(GameState::Won);
    }
}

void MinesweeperCore::toggleFlag(int row, int col) {
    if (!canPlayCell(row, col)) return;

    Cell& cell = m_board[row][col];
    if (cell.state == CellState::Revealed) return;

    const bool shouldBeFlagged = cell.state == CellState::Hidden;
    cell.state = shouldBeFlagged ? CellState::Flagged : CellState::Hidden;
    m_flagCount += shouldBeFlagged ? 1 : -1;
    notifyFlagChanged(row, col, shouldBeFlagged);
}

void MinesweeperCore::addObserver(std::shared_ptr<IMinesweeperObserver> observer) {
    attach(observer);
}

void MinesweeperCore::removeObserver(std::shared_ptr<IMinesweeperObserver> observer) {
    detach(observer);
}

CellState MinesweeperCore::getCellState(int row, int col) const {
    return m_board.at(row).at(col).state;
}

bool MinesweeperCore::isMine(int row, int col) const {
    return m_board.at(row).at(col).isMine;
}

int MinesweeperCore::getAdjacentMines(int row, int col) const {
    return m_board.at(row).at(col).adjacentMines;
}

bool MinesweeperCore::inBounds(int row, int col) const {
    return row >= 0 && row < m_rows && col >= 0 && col < m_cols;
}

bool MinesweeperCore::canPlayCell(int row, int col) const {
    return m_state == GameState::Ongoing && inBounds(row, col);
}

std::vector<MinesweeperCore::Position> MinesweeperCore::neighborsOf(int row, int col) const {
    std::vector<Position> neighbors;
    neighbors.reserve(8);
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            if (dr == 0 && dc == 0) continue;
            if (inBounds(row + dr, col + dc)) neighbors.emplace_back(row + dr, col + dc);
        }
    }
    return neighbors;
}

void MinesweeperCore::changeGameState(GameState newState) {
    m_state = newState;
    notifyGameState(newState);
}

void MinesweeperCore::placeMines(int safeRow, int safeCol) {
    std::vector<int> candidates;

    auto buildCandidates = [&](bool excludeNeighbors) {
        candidates.clear();
        for (int r = 0; r < m_rows; ++r) {
            for (int c = 0; c < m_cols; ++c) {
                const int rowDistance = std::abs(r - safeRow);
                const int colDistance = std::abs(c - safeCol);
                const int safeRadius = excludeNeighbors ? 1 : 0;
                const bool inSafeZone = rowDistance <= safeRadius && colDistance <= safeRadius;
                if (!inSafeZone) candidates.push_back(r * m_cols + c);
            }
        }
        };

    buildCandidates(true);
    if (static_cast<int>(candidates.size()) < m_mineCount) {
        buildCandidates(false);
    }

    std::shuffle(candidates.begin(), candidates.end(), m_rng);
    for (int i = 0; i < m_mineCount; ++i) {
        const int index = candidates[i];
        m_board[index / m_cols][index % m_cols].isMine = true;
    }

    computeAdjacentCounts();
    m_minesPlaced = true;
}

void MinesweeperCore::computeAdjacentCounts() {
    for (int r = 0; r < m_rows; ++r) {
        for (int c = 0; c < m_cols; ++c) {
            const auto neighbors = neighborsOf(r, c);
            m_board[r][c].adjacentMines = static_cast<int>(
                std::count_if(neighbors.begin(), neighbors.end(), [&](const Position& p) {
                    return m_board[p.first][p.second].isMine;
                    }));
        }
    }
}

void MinesweeperCore::floodReveal(int row, int col) {
    std::queue<Position> pending;

    auto reveal = [&](int r, int c) {
        Cell& cell = m_board[r][c];
        cell.state = CellState::Revealed;
        ++m_revealedCount;
        notifyCellRevealed(r, c, cell.adjacentMines);
        if (cell.adjacentMines == 0) pending.push({ r, c });
        };

    reveal(row, col);

    while (!pending.empty()) {
        const auto [r, c] = pending.front();
        pending.pop();

        for (const auto& [nr, nc] : neighborsOf(r, c)) {
            if (m_board[nr][nc].state == CellState::Hidden) reveal(nr, nc);
        }
    }
}