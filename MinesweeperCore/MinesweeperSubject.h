#pragma once
#include "Enums.h"
#include "IMinesweeperObserver.h"
#include <memory>
#include <vector>

class MinesweeperSubject {
public:
    void attach(const std::shared_ptr<IMinesweeperObserver>& observer);
    void detach(const std::shared_ptr<IMinesweeperObserver>& observer);

protected:
    MinesweeperSubject() = default;
    ~MinesweeperSubject() = default;

    void notifyCellRevealed(int row, int col, int adjacentMines);
    void notifyFlagChanged(int row, int col, bool isFlagged);
    void notifyGameState(GameState state);

private:
    template <typename Notification>
    void notifyAll(Notification notification) {
        for (const auto& observer : aliveObservers()) notification(*observer);
    }

    std::vector<std::shared_ptr<IMinesweeperObserver>> aliveObservers();

    std::vector<std::weak_ptr<IMinesweeperObserver>> m_observers;
};