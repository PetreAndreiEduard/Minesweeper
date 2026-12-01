#pragma once

#include <QPoint>
#include <QRect>
#include <QTimer>
#include <QWidget>
#include <memory>
#include <vector>

#include "IMinesweeperGame.h"
#include "Win98Painter.h"

class QPainter;
class GameViewObserver;

class GameView : public QWidget {
public:
    explicit GameView(QWidget* parent = nullptr);
    ~GameView() override;

    void newGame(Difficulty difficulty);
    void restart();

    void cellRevealed(int row, int col, int adjacentMines);
    void flagChanged();
    void gameStateChanged(GameState state);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    enum class PressMode { None, Reveal, Chord, Face };

    static constexpr int kScale = 2;
    static constexpr int kCell = 16;
    static constexpr int kHeaderHeight = 37;
    static constexpr int kBoardOffset = 3;
    static constexpr int kOuterBorder = 3;
    static constexpr int kMargin = 6;
    static constexpr int kCounterWidth = 41;
    static constexpr int kCounterHeight = 25;
    static constexpr int kCounterInset = 7;
    static constexpr int kFaceSize = 26;

    int logicalWidth() const;
    int logicalHeight() const;
    QRect headerRect() const;
    QRect boardRect() const;
    QRect faceRect() const;
    QRect mineCounterRect() const;
    QRect timerRect() const;

    QPoint toLogical(const QPoint& widgetPos) const;
    QPoint cellAt(const QPoint& logicalPos) const;
    bool isValidCell(const QPoint& cell) const;
    int indexOf(int row, int col) const;
    bool isGameOver() const;
    Win98::Face currentFace() const;
    bool isCellPressed(int row, int col) const;

    void revealTracked(int row, int col);
    void chord(int row, int col);
    int countFlagsAround(int row, int col) const;
    void updatePress(const QPoint& logicalPos);

    void paintCell(QPainter& painter, int row, int col) const;

    std::shared_ptr<IMinesweeperGame> m_game;
    std::shared_ptr<GameViewObserver> m_observer;

    Difficulty m_difficulty = Difficulty::Beginner;
    int m_rows = 0;
    int m_cols = 0;
    std::vector<int> m_numbers;

    QTimer m_timer;
    int m_seconds = 0;
    bool m_timerStarted = false;

    PressMode m_pressMode = PressMode::None;
    QPoint m_pressCell{ -1, -1 };
    bool m_faceDown = false;

    int m_lastTarget = -1;
    int m_exploded = -1;
};