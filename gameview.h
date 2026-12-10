#ifndef GAMEVIEW_H
#define GAMEVIEW_H

#include <QGraphicsView>
#include <QGraphicsScene>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QFocusEvent>
#include <QSet>

class GameView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit GameView(QGraphicsScene* scene, QWidget* parent = nullptr);

    const QSet<int>& pressedKeys() const { return m_pressedKeys; }

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent* e) override;

    void keyPressEvent(QKeyEvent* e) override;

    void keyReleaseEvent(QKeyEvent* e) override;

    void focusOutEvent(QFocusEvent* e) override;

private:
    QSet<int> m_pressedKeys;
};

#endif
