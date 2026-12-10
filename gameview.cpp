#include "gameview.h"

GameView::GameView(QGraphicsScene* scene, QWidget* parent)
    : QGraphicsView(scene, parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
}

void GameView::mousePressEvent(QMouseEvent* e)
{
    emit clicked();
    QGraphicsView::mousePressEvent(e);
}

void GameView::keyPressEvent(QKeyEvent* e)
{
    if (e->isAutoRepeat())
        return;
    m_pressedKeys.insert(e->key());
}

void GameView::keyReleaseEvent(QKeyEvent* e)
{
    if (e->isAutoRepeat())
        return;
    m_pressedKeys.remove(e->key());
}

void GameView::focusOutEvent(QFocusEvent* e)
{
    m_pressedKeys.clear();
    QGraphicsView::focusOutEvent(e);
}
