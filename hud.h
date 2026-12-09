#ifndef HUD_H
#define HUD_H

#include <QObject>
#include <QGraphicsScene>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QBrush>
#include <QPen>
#include <QFont>
#include <QString>
#include "player.h"

class HUD : public QObject
{
    Q_OBJECT

public:
    HUD(QGraphicsScene* scene, Player* p1, Player* p2, QObject* parent = nullptr);

    void setLevel(int n);

private:
    struct Bar {
        QGraphicsRectItem*       background = nullptr;
        QGraphicsRectItem*       fill       = nullptr;
        QGraphicsSimpleTextItem* label      = nullptr;
        QGraphicsSimpleTextItem* value      = nullptr;
        qreal x = 0, y = 0;
    };

    static constexpr qreal kBarWidth  = 150;
    static constexpr qreal kBarHeight = 14;
    static constexpr qreal kHudZ      = 100;

    Bar m_bar1;
    Bar m_bar2;
    QGraphicsSimpleTextItem* m_levelText = nullptr;

    Bar makeBar(QGraphicsScene* scene, qreal x, qreal y, const QString& name);

    void updateBar(Bar& bar, int hp, int maxHp);
};

#endif
