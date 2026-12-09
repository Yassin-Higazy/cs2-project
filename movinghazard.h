#ifndef MOVINGHAZARD_H
#define MOVINGHAZARD_H

#include "hazard.h"

class QGraphicsRectItem;

// guardian that walks back and forth, it doesn't check walls
class MovingHazard : public Hazard
{
public:
    MovingHazard(qreal x, qreal y, qreal w, qreal h, int damage,
                 qreal speed, bool horizontal, qreal range);

    void tick(Player* p1, Player* p2) override;
    void reset() override;

private:
    void updateEyes();

    QPointF startPos;
    qreal speed;
    bool horizontal;
    qreal range;
    qreal travelled;   // distance from the start
    int direction;     // 1 forward, -1 back

    QGraphicsRectItem* leftEye;
    QGraphicsRectItem* rightEye;
};

#endif
