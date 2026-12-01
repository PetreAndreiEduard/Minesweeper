#pragma once

#include <QMainWindow>

class GameView;

class MinesweeperUI : public QMainWindow
{
    Q_OBJECT

public:
    MinesweeperUI(QWidget* parent = nullptr);
    ~MinesweeperUI();

private:
    void createMenus();
    void createWindowIcon();

    GameView* m_view;
};