#include "timeddoorpuzzle.h"
#include "player.h"

const int DoorwayDamage = 10; // the amount of damage the players take if they are in the doorway when the vault gate closes


// the constructor takes the scene, level number, the x and y of the pressure plate, the x, y, width and height of the vault gate, the number of ticks before it closes again, the x and y of the chest, and the clue in the chest
TimedDoorPuzzle::TimedDoorPuzzle(QGraphicsScene *s, int level, qreal plateX, qreal plateY, qreal gateX, qreal gateY, qreal gateW, qreal gateH, int countdownTicks, qreal chestX, qreal chestY, Clue clue, QObject *parent)
    : Puzzle(s, level, parent), countdown(countdownTicks), chestOpened(false)
{
    plate = new PressurePlate(plateX, plateY, 44, 44);
    gate = new VaultGate(gateX, gateY, gateW, gateH);
    chest = new CluePickup(chestX, chestY, 30, 24, clue);

    scene->addItem(plate);
    scene->addItem(gate);
    scene->addItem(chest);

    reset();
}


// called every tick, checks if the players are on the pressure plate, opens the vault gate if they are, and checks if they are in the doorway when it closes
void TimedDoorPuzzle::tick(Player *p1, Player *p2)
{
    plate->checkPlayers(p1, p2);

    if (chestOpened)
        return;

    if (plate->justPressed())
    {
        gate->open();
        gate->startCountdown(countdown);
    }

    if (gate->updateCountdown())
    {
        damageDoorway(p1, p2);
    }

    if (gate->isOpen() && chest->checkPlayers(p1, p2))
    {
        chestOpened = true;
        solved = true;
        emit clueEarned(chest->getClue());
        gate->lockOpen();
    }
}


// called when the gate slams shut: anyone standing in the doorway takes damage
// and gets pushed to the side of the gate they are closer to (above or below),
// so they don't get stuck inside the closed gate
void TimedDoorPuzzle::damageDoorway(Player* p1, Player* p2)
{
    QRectF doorway = gate->sceneBoundingRect();
    Player* players[2] = {p1, p2};

    for (int i = 0; i < 2; i++)
    {
        if (!players[i])
            continue;

        QRectF box = players[i]->shape().boundingRect();
        QRectF body = players[i]->mapRectToScene(box);

        if (body.intersects(doorway))
        {
            if (body.center().y() < doorway.center().y())
                players[i]->setY(doorway.top() - box.bottom() - 1);
            else
                players[i]->setY(doorway.bottom() - box.top() + 1);

            players[i]->takeDamage(DoorwayDamage);
        }
    }
}
// back to how it was at the start of the level
void TimedDoorPuzzle::reset()
{
    plate->reset();
    gate->reset();
    chest->reset();
    chestOpened = false;
    solved = false;
    chest->setActive(true);
}