#include "GameView.h"
#include "GameViewObserver.h"
#include "MinesweeperFactory.h"

#include <QMouseEvent>
#include <QPainter>
#include <cstdlib>

GameView::GameView(QWidget* parent)
    : QWidget(parent),
    m_game(createMinesweeperGame()),
    m_observer(std::make_shared<GameViewObserver>(this)) {
    m_game->addObserver(m_observer);

    connect(&m_timer, &QTimer::timeout, this, [this]() {
        if (m_seconds < 999) ++m_seconds;
        update();
        });

    newGame(Difficulty::Beginner);
}

GameView::~GameView() = default;

void GameView::newGame(Difficulty difficulty) {
    m_difficulty = difficulty;
    m_game->startNewGame(difficulty);

    m_rows = m_game->getRows();
    m_cols = m_game->getCols();
    m_numbers.assign(static_cast<size_t>(m_rows) * m_cols, -1);

    m_timer.stop();
    m_seconds = 0;
    m_timerStarted = false;

    m_pressMode = PressMode::None;
    m_pressCell = QPoint(-1, -1);
    m_faceDown = false;
    m_lastTarget = -1;
    m_exploded = -1;

    setFixedSize(logicalWidth() * kScale, logicalHeight() * kScale);
    update();
}

void GameView::restart() {
    newGame(m_difficulty);
}

void GameView::cellRevealed(int row, int col, int adjacentMines) {
    m_numbers[indexOf(row, col)] = adjacentMines;
    if (!m_timerStarted) {
        m_timerStarted = true;
        m_seconds = 1;
        m_timer.start(1000);
    }
    update();
}

void GameView::flagChanged() {
    update();
}

void GameView::gameStateChanged(GameState state) {
    if (state == GameState::Lost) m_exploded = m_lastTarget;
    if (state != GameState::Ongoing) m_timer.stop();
    update();
}

int GameView::logicalWidth() const {
    return m_cols * kCell + 2 * (kOuterBorder + kMargin + kBoardOffset);
}

int GameView::logicalHeight() const {
    return m_rows * kCell + kHeaderHeight + 2 * (kOuterBorder + kMargin + kBoardOffset) + kMargin;
}

QRect GameView::headerRect() const {
    return QRect(kOuterBorder + kMargin, kOuterBorder + kMargin,
        m_cols * kCell + 2 * kBoardOffset, kHeaderHeight);
}

QRect GameView::boardRect() const {
    const QRect header = headerRect();
    return QRect(header.x(), header.bottom() + 1 + kMargin,
        m_cols * kCell + 2 * kBoardOffset, m_rows * kCell + 2 * kBoardOffset);
}

QRect GameView::faceRect() const {
    const QRect header = headerRect();
    return QRect(header.x() + (header.width() - kFaceSize) / 2,
        header.y() + (header.height() - kFaceSize) / 2,
        kFaceSize, kFaceSize);
}

QRect GameView::mineCounterRect() const {
    const QRect header = headerRect();
    return QRect(header.x() + kCounterInset,
        header.y() + (header.height() - kCounterHeight) / 2,
        kCounterWidth, kCounterHeight);
}

QRect GameView::timerRect() const {
    const QRect header = headerRect();
    return QRect(header.x() + header.width() - kCounterInset - kCounterWidth,
        header.y() + (header.height() - kCounterHeight) / 2,
        kCounterWidth, kCounterHeight);
}

QPoint GameView::toLogical(const QPoint& widgetPos) const {
    return QPoint(widgetPos.x() / kScale, widgetPos.y() / kScale);
}

QPoint GameView::cellAt(const QPoint& logicalPos) const {
    const QRect board = boardRect();
    const int x = logicalPos.x() - board.x() - kBoardOffset;
    const int y = logicalPos.y() - board.y() - kBoardOffset;
    if (x < 0 || y < 0) return QPoint(-1, -1);

    const QPoint cell(x / kCell, y / kCell);
    return isValidCell(cell) ? cell : QPoint(-1, -1);
}

bool GameView::isValidCell(const QPoint& cell) const {
    return cell.x() >= 0 && cell.x() < m_cols && cell.y() >= 0 && cell.y() < m_rows;
}

int GameView::indexOf(int row, int col) const {
    return row * m_cols + col;
}

bool GameView::isGameOver() const {
    return m_game->getGameState() != GameState::Ongoing;
}

Win98::Face GameView::currentFace() const {
    if (m_faceDown) return Win98::Face::Smile;
    switch (m_game->getGameState()) {
    case GameState::Won: return Win98::Face::Cool;
    case GameState::Lost: return Win98::Face::Dead;
    default: break;
    }
    if (m_pressMode == PressMode::Reveal || m_pressMode == PressMode::Chord) return Win98::Face::Surprised;
    return Win98::Face::Smile;
}

bool GameView::isCellPressed(int row, int col) const {
    if (!isValidCell(m_pressCell)) return false;
    if (m_pressMode == PressMode::Reveal) return m_pressCell.x() == col && m_pressCell.y() == row;
    if (m_pressMode == PressMode::Chord)
        return std::abs(m_pressCell.x() - col) <= 1 && std::abs(m_pressCell.y() - row) <= 1;
    return false;
}

void GameView::revealTracked(int row, int col) {
    m_lastTarget = indexOf(row, col);
    m_game->revealCell(row, col);
}

int GameView::countFlagsAround(int row, int col) const {
    int flags = 0;
    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            const QPoint n(col + dc, row + dr);
            if ((dr || dc) && isValidCell(n) && m_game->getCellState(n.y(), n.x()) == CellState::Flagged)
                ++flags;
        }
    }
    return flags;
}

void GameView::chord(int row, int col) {
    if (m_game->getCellState(row, col) != CellState::Revealed) return;

    const int number = m_numbers[indexOf(row, col)];
    if (number <= 0 || countFlagsAround(row, col) != number) return;

    for (int dr = -1; dr <= 1; ++dr) {
        for (int dc = -1; dc <= 1; ++dc) {
            const QPoint n(col + dc, row + dr);
            if (!(dr || dc) || !isValidCell(n)) continue;
            if (m_game->getCellState(n.y(), n.x()) != CellState::Hidden) continue;
            revealTracked(n.y(), n.x());
            if (isGameOver()) return;
        }
    }
}

void GameView::updatePress(const QPoint& logicalPos) {
    if (m_pressMode == PressMode::Face) {
        m_faceDown = faceRect().contains(logicalPos);
    }
    else if (m_pressMode == PressMode::Reveal || m_pressMode == PressMode::Chord) {
        m_pressCell = cellAt(logicalPos);
    }
    update();
}

void GameView::mousePressEvent(QMouseEvent* event) {
    const QPoint pos = toLogical(event->position().toPoint());

    if (event->button() == Qt::LeftButton && faceRect().contains(pos)) {
        m_pressMode = PressMode::Face;
        m_faceDown = true;
        update();
        return;
    }

    if (isGameOver() || m_pressMode == PressMode::Face) return;

    const QPoint cell = cellAt(pos);
    const Qt::MouseButtons buttons = event->buttons();
    const bool bothButtons = (buttons & Qt::LeftButton) && (buttons & Qt::RightButton);

    if (event->button() == Qt::MiddleButton || bothButtons) {
        m_pressMode = PressMode::Chord;
        m_pressCell = cell;
        update();
        return;
    }

    if (event->button() == Qt::RightButton) {
        if (isValidCell(cell)) m_game->toggleFlag(cell.y(), cell.x());
        return;
    }

    if (event->button() == Qt::LeftButton) {
        m_pressMode = PressMode::Reveal;
        m_pressCell = cell;
        update();
    }
}

void GameView::mouseMoveEvent(QMouseEvent* event) {
    if (m_pressMode == PressMode::None) return;
    updatePress(toLogical(event->position().toPoint()));
}

void GameView::mouseReleaseEvent(QMouseEvent* event) {
    const QPoint pos = toLogical(event->position().toPoint());
    const PressMode mode = m_pressMode;
    const QPoint cell = cellAt(pos);

    if (mode == PressMode::Face) {
        if (event->button() != Qt::LeftButton) return;
        m_pressMode = PressMode::None;
        m_faceDown = false;
        if (faceRect().contains(pos)) restart();
        update();
        return;
    }

    if (mode == PressMode::Chord) {
        m_pressMode = PressMode::None;
        m_pressCell = QPoint(-1, -1);
        if (isValidCell(cell) && !isGameOver()) chord(cell.y(), cell.x());
        update();
        return;
    }

    if (mode == PressMode::Reveal && event->button() == Qt::LeftButton) {
        m_pressMode = PressMode::None;
        m_pressCell = QPoint(-1, -1);
        if (isValidCell(cell) && !isGameOver()) revealTracked(cell.y(), cell.x());
        update();
    }
}

void GameView::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.scale(kScale, kScale);

    const QRect all(0, 0, logicalWidth(), logicalHeight());
    p.fillRect(all, Win98::kFace);
    Win98::drawBevel(p, all, kOuterBorder, Win98::kLight, Win98::kShadow);
    Win98::drawBevel(p, headerRect(), 2, Win98::kShadow, Win98::kLight);
    Win98::drawBevel(p, boardRect(), kBoardOffset, Win98::kShadow, Win98::kLight);

    const int minesLeft = m_game->getGameState() == GameState::Won
        ? 0
        : m_game->getMineCount() - m_game->getFlagCount();
    Win98::drawCounter(p, mineCounterRect(), minesLeft);
    Win98::drawCounter(p, timerRect(), m_seconds);
    Win98::drawFace(p, faceRect(), currentFace(), m_faceDown);

    for (int r = 0; r < m_rows; ++r)
        for (int c = 0; c < m_cols; ++c)
            paintCell(p, r, c);
}

void GameView::paintCell(QPainter& p, int row, int col) const {
    const QRect board = boardRect();
    const int x = board.x() + kBoardOffset + col * kCell;
    const int y = board.y() + kBoardOffset + row * kCell;

    const GameState state = m_game->getGameState();
    const CellState cellState = m_game->getCellState(row, col);
    const bool mine = state != GameState::Ongoing && m_game->isMine(row, col);

    if (cellState == CellState::Revealed) {
        Win98::drawOpenCell(p, x, y, kCell, Win98::kFace);
        const int number = m_numbers[indexOf(row, col)];
        if (number > 0) Win98::drawNumber(p, x, y, kCell, number);
        return;
    }

    if (cellState == CellState::Flagged) {
        if (state == GameState::Lost && !mine) {
            Win98::drawOpenCell(p, x, y, kCell, Win98::kFace);
            Win98::drawMine(p, x, y);
            Win98::drawCross(p, x, y);
        }
        else {
            Win98::drawRaisedCell(p, x, y, kCell);
            Win98::drawFlag(p, x, y);
        }
        return;
    }

    if (state == GameState::Lost && mine) {
        const bool exploded = indexOf(row, col) == m_exploded;
        Win98::drawOpenCell(p, x, y, kCell, exploded ? QColor(Qt::red) : Win98::kFace);
        Win98::drawMine(p, x, y);
    }
    else if (state == GameState::Won && mine) {
        Win98::drawRaisedCell(p, x, y, kCell);
        Win98::drawFlag(p, x, y);
    }
    else if (isCellPressed(row, col)) {
        Win98::drawOpenCell(p, x, y, kCell, Win98::kFace);
    }
    else {
        Win98::drawRaisedCell(p, x, y, kCell);
    }
}