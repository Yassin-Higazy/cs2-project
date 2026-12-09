#ifndef ACIDPOOL_H
#define ACIDPOOL_H

#include "hazard.h"

// green acid, always on, hurts anyone standing in it
class AcidPool : public Hazard
{
public:
    AcidPool(qreal x, qreal y, qreal w, qreal h, int damage);

    void tick(Player* p1, Player* p2) override;
    void reset() override;

private:
    void updateLook();

    int tickCounter;
    bool bubbleFrame;
};

#endif
