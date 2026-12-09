#ifndef TIMEDDOORPUZZLE_H
#define TIMEDDOORPUZZLE_H
#include "puzzle.h"
#include "pressureplate.h"
#include "vaultgate.h"
#include "cluepickup.h"


//the class for the timed door puzzle, which has a pressure plate, a vault gate, and a chest with a clue in it
// it works like this: the players step on the pressure plate, which opens the vault gate for a few seconds, and they have to get through it to get the clue in the chest before it closes again
// if the players are in the doorway when it closes, they take damage

class TimedDoorPuzzle : public Puzzle
{
    Q_OBJECT
public:
    // constructor, takes the scene, level number, the x and y of the pressure plate, the x, y, width and height of the vault gate, the number of ticks before it closes again, the x and y of the chest, and the clue in the chest
    TimedDoorPuzzle(QGraphicsScene *s, int level, qreal plateX, qreal plateY, qreal gateX, qreal gateY, qreal gateW, qreal gateH, int countdownTicks, qreal chestX, qreal chestY, Clue clue, QObject *parent = nullptr);
    // called every tick, checks if the players are on the pressure plate, opens the vault gate if they are, and checks if they are in the doorway when it closes
    void tick(Player *p1, Player *p2) override;

    // back to how it was at the start of the level
    void reset() override;

private:
    PressurePlate *plate; // the pressure plate that opens the vault gate
    VaultGate *gate; // the vault gate that opens when the pressure plate is pressed
    CluePickup *chest; // the chest that contains the clue, which is only accessible when the vault gate is open
    int countdown; // the number of ticks before the vault gate closes again
    bool chestOpened; // true if the players have opened the chest and taken the clue
    void damageDoorway(Player* p1, Player* p2); // damages the players if they are in the doorway when the vault gate closes
};
#endif // TIMEDDOORPUZZLE_H