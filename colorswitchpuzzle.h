#ifndef COLORSWITCHPUZZLE_H
#define COLORSWITCHPUZZLE_H

#include <QList>
#include <QColor>
#include <QString>
#include "puzzle.h"
#include "pressureplate.h"
#include "cluepickup.h"

// 4 tiles keep changing colour, players step on the colours in the right order
// wrong colour = damage and the order starts again
class ColorSwitchPuzzle : public Puzzle
{
    Q_OBJECT

public:
    static const QColor BLUE;
    static const QColor GOLD;
    static const QColor SILVER;
    static const QColor RED;

    // switchTicks = how long a colour stays on a tile (smaller = harder)
    ColorSwitchPuzzle(QGraphicsScene* s, int level, qreal x, qreal y,
                      QList<QColor> order, QString hint,
                      Clue clue, qreal clueX, qreal clueY,
                      int switchTicks = 90, QObject* parent = nullptr);

    void tick(Player* p1, Player* p2) override;
    void reset() override;

private:
    QColor colorOf(int i) const;
    void paintTiles();
    void wrongStep(Player* who);
    void makeHintPanel(qreal x, qreal y, QString hint);
    void updateProgress();

    QList<QColor> palette;
    QList<QColor> correctOrder;
    QList<PressurePlate*> tiles;
    QList<QGraphicsRectItem*> progressLights;
    CluePickup* clueChest;

    int currentStep;
    int switchTicks;
    int tickCounter;
    int shift;        // how many times the colours moved
    int flashTicks;
    int wrongDamage;
};

#endif
