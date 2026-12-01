#include "MinesweeperUI.h"
#include "GameView.h"
#include "Win98Painter.h"

#include <QAction>
#include <QActionGroup>
#include <QIcon>
#include <QLayout>
#include <QMenu>
#include <QMenuBar>
#include <QPainter>
#include <QPixmap>
#include <utility>

MinesweeperUI::MinesweeperUI(QWidget* parent)
    : QMainWindow(parent),
    m_view(new GameView(this))
{
    setWindowTitle("Minesweeper");
    setCentralWidget(m_view);
    createMenus();
    createWindowIcon();
    layout()->setSizeConstraint(QLayout::SetFixedSize);
}

MinesweeperUI::~MinesweeperUI()
{}

void MinesweeperUI::createMenus() {
    QMenu* gameMenu = menuBar()->addMenu("&Game");

    QAction* newAction = gameMenu->addAction("&New");
    newAction->setShortcut(Qt::Key_F2);
    connect(newAction, &QAction::triggered, this, [this]() { m_view->restart(); });

    gameMenu->addSeparator();

    auto* levels = new QActionGroup(this);
    const std::pair<const char*, Difficulty> options[] = {
        { "&Beginner", Difficulty::Beginner },
        { "&Intermediate", Difficulty::Intermediate },
        { "&Expert", Difficulty::Expert },
    };

    for (const auto& [name, difficulty] : options) {
        QAction* action = gameMenu->addAction(name);
        action->setCheckable(true);
        action->setChecked(difficulty == Difficulty::Beginner);
        levels->addAction(action);
        const Difficulty level = difficulty;
        connect(action, &QAction::triggered, this, [this, level]() { m_view->newGame(level); });
    }

    gameMenu->addSeparator();

    QAction* exitAction = gameMenu->addAction("E&xit");
    connect(exitAction, &QAction::triggered, this, &QWidget::close);
}

void MinesweeperUI::createWindowIcon() {
    QPixmap icon(32, 32);
    icon.fill(Qt::transparent);
    {
        QPainter painter(&icon);
        painter.scale(2, 2);
        Win98::drawMine(painter, 0, 0);
    }
    setWindowIcon(QIcon(icon));
}