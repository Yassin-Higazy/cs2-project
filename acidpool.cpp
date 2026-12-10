#include "acidpool.h"
#include "player.h"
#include <QBrush>
#include <QPen>

const int BUBBLE_TICKS = 20;

AcidPool::AcidPool(qreal x, qreal y, qreal w, qreal h, int dmg)
    : Hazard(x, y, w, h, dmg)
{
    setZValue(2);
    reset();
}

void AcidPool::tick(Player* p1, Player* p2)
{
    // bubble animation
    tickCounter++;
    if (tickCounter % BUBBLE_TICKS == 0) {
        bubbleFrame = !bubbleFrame;
        updateLook();
    }

    Hazard::tick(p1, p2);
}

void AcidPool::reset()
{
    tickCounter = 0;
    bubbleFrame = false;
    updateLook();
}

void AcidPool::updateLook()
{
    if (bubbleFrame)
        setBrush(QBrush(QColor(110, 220, 70), Qt::Dense4Pattern));
    else
        setBrush(QBrush(QColor(70, 190, 50), Qt::Dense3Pattern));
    setPen(QPen(QColor(30, 110, 30), 3));
}
