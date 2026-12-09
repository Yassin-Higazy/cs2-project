#include "movinghazard.h"
#include "player.h"
#include <QGraphicsRectItem>
#include <QBrush>
#include <QPen>

MovingHazard::MovingHazard(qreal x, qreal y, qreal w, qreal h, int dmg,
                           qreal spd, bool horiz, qreal rng)
    : Hazard(x, y, w, h, dmg)
{
    startPos = QPointF(x, y);
    speed = spd;
    horizontal = horiz;
    range = rng;

    setBrush(QColor(75, 55, 90));
    setPen(QPen(QColor(35, 20, 45), 2));
    setZValue(4);

    // eyes are children so they move with it
    leftEye = new QGraphicsRectItem(0, 0, 6, 6, this);
    rightEye = new QGraphicsRectItem(0, 0, 6, 6, this);
    leftEye->setBrush(QColor(255, 210, 60));
    rightEye->setBrush(QColor(255, 210, 60));
    leftEye->setPen(Qt::NoPen);
    rightEye->setPen(Qt::NoPen);

    reset();
}

void MovingHazard::tick(Player* p1, Player* p2)
{
    travelled += direction * speed;

    // turn around at the ends
    if (travelled >= range) {
        travelled = range;
        direction = -1;
        updateEyes();
    } else if (travelled <= 0) {
        travelled = 0;
        direction = 1;
        updateEyes();
    }

    if (horizontal)
        setPos(startPos.x() + travelled, startPos.y());
    else
        setPos(startPos.x(), startPos.y() + travelled);

    Hazard::tick(p1, p2);
}

void MovingHazard::reset()
{
    travelled = 0;
    direction = 1;
    setPos(startPos);
    updateEyes();
}

// eyes look the way it is walking
void MovingHazard::updateEyes()
{
    qreal w = rect().width();
    qreal h = rect().height();

    if (horizontal) {
        qreal shift = (direction > 0) ? w * 0.15 : -w * 0.15;
        leftEye->setPos(w * 0.3 - 3 + shift, h * 0.3);
        rightEye->setPos(w * 0.7 - 3 + shift, h * 0.3);
    } else {
        qreal shift = (direction > 0) ? h * 0.15 : -h * 0.15;
        leftEye->setPos(w * 0.3 - 3, h * 0.4 - 3 + shift);
        rightEye->setPos(w * 0.7 - 3, h * 0.4 - 3 + shift);
    }
}
