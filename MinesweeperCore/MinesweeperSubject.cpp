#include "MinesweeperSubject.h"
#include <algorithm>

void MinesweeperSubject::attach(const std::shared_ptr<IMinesweeperObserver>& observer) {
    if (!observer) return;

    const auto alive = aliveObservers();
    if (std::find(alive.begin(), alive.end(), observer) != alive.end()) return;

    m_observers.push_back(observer);
}

void MinesweeperSubject::detach(const std::shared_ptr<IMinesweeperObserver>& observer) {
    if (!observer) return;

    m_observers.erase(
        std::remove_if(m_observers.begin(), m_observers.end(),
            [&](const std::weak_ptr<IMinesweeperObserver>& weak) {
                const auto locked = weak.lock();
                return !locked || locked == observer;
            }),
        m_observers.end());
}

std::vector<std::shared_ptr<IMinesweeperObserver>> MinesweeperSubject::aliveObservers() {
    std::vector<std::shared_ptr<IMinesweeperObserver>> alive;
    std::vector<std::weak_ptr<IMinesweeperObserver>> kept;

    for (const auto& weak : m_observers) {
        if (auto locked = weak.lock()) {
            alive.push_back(std::move(locked));
            kept.push_back(weak);
        }
    }
    m_observers = std::move(kept);
    return alive;
}

void MinesweeperSubject::notifyCellRevealed(int row, int col, int adjacentMines) {
    notifyAll([&](IMinesweeperObserver& observer) { observer.onCellRevealed(row, col, adjacentMines); });
}

void MinesweeperSubject::notifyFlagChanged(int row, int col, bool isFlagged) {
    notifyAll([&](IMinesweeperObserver& observer) { observer.onCellFlagChanged(row, col, isFlagged); });
}

void MinesweeperSubject::notifyGameState(GameState state) {
    notifyAll([&](IMinesweeperObserver& observer) { observer.onGameStateChanged(state); });
}