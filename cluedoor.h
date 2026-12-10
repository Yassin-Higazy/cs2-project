#ifndef CLUEDOOR_H
#define CLUEDOOR_H

#include <QGraphicsSimpleTextItem>
#include "puzzle.h"
#include "vaultgate.h"
#include "cluetracker.h"

// a puzzle where the players have to find a clue to open a vault gate
class ClueDoor : public Puzzle
{
    Q_OBJECT

public:
    // the constructor takes the scene, level number, the clue tracker, the title of the clue that opens the vault gate, and the x, y, width and height of the vault gate
    ClueDoor(QGraphicsScene* s, int level, ClueTracker* tracker, QString clueTitle,
             qreal x, qreal y, qreal w, qreal h, QObject* parent = nullptr);

    // called every tick, checks if the players are near the vault gate and have the clue to open it
    void tick(Player* p1, Player* p2) override;
    // back to how it was at the start of the level
    void reset() override;

private:
    bool playerNear(Player* p); // returns true if the player is near the vault gate
    ClueTracker* tracker;// the clue tracker that keeps track of the clues the players have found
    QString clueTitle;// the title of the clue that opens the vault gate
    VaultGate* gate;// the vault gate that opens when the players have the clue
    QGraphicsSimpleTextItem* clueText;  // the text that tells the players what clue they need to open the vault gate
};

#endif // CLUEDOOR_H