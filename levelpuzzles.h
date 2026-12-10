#ifndef LEVELPUZZLES_H
#define LEVELPUZZLES_H
#include <QGraphicsScene>
#include <QGraphicsSimpleTextItem>
#include <QList>
#include <QtMath>
#include "puzzle.h"
#include "pressureplate.h"
#include "cluepickup.h"
#include "vaultgate.h"
#include "cluetracker.h"
#include "hazard.h"
#include "player.h"

// a trap that walks between two points and hurts whoever it touches
class PatrolHazard : public Hazard
{
public:
    PatrolHazard(qreal x, qreal y, qreal w, qreal h, int dmg, qreal endX, qreal endY, qreal speed)
        : Hazard(x, y, w, h, dmg)
    {
        startPos = QPointF(x, y);
        endPos = QPointF(endX, endY);
        target = endPos;
        step = speed;
        setBrush(QColor(200, 90, 20));
    }

    // move a bit towards the target, turn around when we get there
    void tick(Player* p1, Player* p2) override
    {
        QPointF d = target - pos();
        qreal len = qSqrt(d.x() * d.x() + d.y() * d.y());
        if (len <= step)
        {
            setPos(target);
            if (target == endPos)
                target = startPos;
            else
                target = endPos;
        }
        else
            setPos(pos() + d * (step / len));
        Hazard::tick(p1, p2);
    }

    // back to the start of the path
    void reset() override
    {
        setPos(startPos);
        target = endPos;
    }

private:
    QPointF startPos;
    QPointF endPos;
    QPointF target;
    qreal step;
};
// co-op puzzle: one player stands on the plate to keep the door open,
// the other one goes in and takes the chest
class HoldDoorPuzzle : public Puzzle
{
public:
    HoldDoorPuzzle(QGraphicsScene* s, int level, QPointF platePos, QRectF doorRect,
                   QPointF chestPos, Clue clue, QObject* parent = nullptr)
        : Puzzle(s, level, parent)
    {
        doorArea = doorRect;
        plate = new PressurePlate(platePos.x(), platePos.y(), 44, 44);
        door = new VaultGate(doorRect.x(), doorRect.y(), doorRect.width(), doorRect.height());
        chest = new CluePickup(chestPos.x(), chestPos.y(), 30, 24, clue);
        scene->addItem(plate);
        scene->addItem(door);
        scene->addItem(chest);
        reset();
    }

    void tick(Player* p1, Player* p2) override
    {
        plate->checkPlayers(p1, p2);

        if (!solved)
        {
            if (plate->isPressed())
                door->open();
            else if (!playerInDoorway(p1) && !playerInDoorway(p2))
                door->close();   // it only closes when nobody is standing in the doorway
        }

        // taking the chest solves the puzzle and keeps the door open
        if (chest->checkPlayers(p1, p2))
        {
            solved = true;
            door->lockOpen();
            emit clueEarned(chest->getClue());
        }
    }

    void reset() override
    {
        solved = false;
        plate->reset();
        door->reset();
        chest->reset();
        chest->setActive(true);
    }

private:
    bool playerInDoorway(Player* p)
    {
        return p && p->sceneBoundingRect().intersects(doorArea);
    }

    PressurePlate* plate;
    VaultGate* door;
    CluePickup* chest;
    QRectF doorArea;
};
// puzzle that uses a clue from an earlier level
// the pad only unlocks the door if we already have that clue
class ClueLockPuzzle : public Puzzle
{
public:
    ClueLockPuzzle(QGraphicsScene* s, int level, ClueTracker* t, QString neededClue,
                   QPointF padPos, QRectF doorRect, QPointF chestPos, Clue clue,
                   QObject* parent = nullptr)
        : Puzzle(s, level, parent)
    {
        tracker = t;
        needed = neededClue;
        pad = new PressurePlate(padPos.x(), padPos.y(), 40, 40, "?");
        door = new VaultGate(doorRect.x(), doorRect.y(), doorRect.width(), doorRect.height());
        chest = new CluePickup(chestPos.x(), chestPos.y(), 30, 24, clue);
        hint = new QGraphicsSimpleTextItem("Needs the clue: " + neededClue);
        hint->setBrush(Qt::white);
        hint->setPos(padPos.x() - 40, padPos.y() - 24);
        hint->setZValue(5);
        scene->addItem(pad);
        scene->addItem(door);
        scene->addItem(chest);
        scene->addItem(hint);
        reset();
    }
    void tick(Player* p1, Player* p2) override
    {
        pad->checkPlayers(p1, p2);
        // show the hint for about 2 seconds, then hide it
        if (hintTicks > 0)
        {
            hintTicks--;
            if (hintTicks == 0)
                hint->hide();
        }
        if (!unlocked && pad->justPressed())
        {
            if (tracker->hasClue(needed))
            {
                unlocked = true;
                door->lockOpen();
                pad->setColors(QColor(60, 160, 70), QColor(60, 160, 70));
            }
            else
            {
                hint->show();
                hintTicks = 120;
            }
        }
        if (chest->checkPlayers(p1, p2))
        {
            solved = true;
            emit clueEarned(chest->getClue());
        }
    }
    void reset() override
    {
        solved = false;
        unlocked = false;
        hintTicks = 0;
        hint->hide();
        pad->reset();
        pad->setColors(QColor(130, 120, 105), QColor(240, 200, 70));
        door->reset();
        chest->reset();
        chest->setActive(true);
    }
private:
    ClueTracker* tracker;
    QString needed;
    PressurePlate* pad;
    VaultGate* door;
    CluePickup* chest;
    QGraphicsSimpleTextItem* hint;
    bool unlocked;
    int hintTicks;
};
// collect all the relics lying around, then the chest shows up with the clue
class RelicHuntPuzzle : public Puzzle
{
public:
    RelicHuntPuzzle(QGraphicsScene* s, int level, QList<QPointF> relicPositions,
                    QPointF chestPos, Clue clue, QObject* parent = nullptr)
        : Puzzle(s, level, parent)
    {
        for (int i = 0; i < relicPositions.size(); i++)
        {
            QGraphicsRectItem* r = new QGraphicsRectItem(0, 0, 18, 18);
            r->setPos(relicPositions[i]);
            r->setBrush(QColor(150, 60, 200));
            r->setPen(QPen(QColor(120, 80, 20), 2));
            r->setZValue(1);
            scene->addItem(r);
            relics.append(r);
        }
        chest = new CluePickup(chestPos.x(), chestPos.y(), 30, 24, clue);
        scene->addItem(chest);
        reset();
    }
    void tick(Player* p1, Player* p2) override
    {
        // pick up any relic that a player touches
        for (int i = 0; i < relics.size(); i++)
        {
            QGraphicsRectItem* r = relics[i];
            if (r->isVisible() && ((p1 && p1->collidesWithItem(r)) || (p2 && p2->collidesWithItem(r))))
                r->hide();
        }
        // when none are left the chest appears
        if (allTaken() && !chest->isCollected())
            chest->setActive(true);
        if (chest->checkPlayers(p1, p2))
        {
            solved = true;
            emit clueEarned(chest->getClue());
        }
    }
    void reset() override
    {
        solved = false;
        for (int i = 0; i < relics.size(); i++)
            relics[i]->show();
        chest->reset();
        chest->setActive(false);
    }
private:
    bool allTaken()
    {
        for (int i = 0; i < relics.size(); i++)
            if (relics[i]->isVisible())
                return false;
        return true;
    }
    QList<QGraphicsRectItem*> relics;
    CluePickup* chest;
};
#include "wall.h"

// a turret that aims at the closest player and shoots when someone is near
// the bullets hurt whoever they hit and disappear when they touch a wall
class Turret : public Hazard
{
public:
    // dirX and dirY are not used anymore, the turret aims by itself
    Turret(qreal x, qreal y, qreal dirX, qreal dirY, int interval, qreal bulletSpeed, int dmg)
        : Hazard(x, y, 20, 20, dmg)
    {
        Q_UNUSED(dirX);
        Q_UNUSED(dirY);
        every = interval;
        speed = bulletSpeed;
        range = 330;
        timer = 0;
        setBrush(QColor(90, 30, 30));
        setPen(QPen(Qt::black, 2));
    }
    ~Turret() override
    {
        clearBullets();
    }
    void tick(Player* p1, Player* p2) override
    {
        if (!scene())
            return;
        timer++;
        if (timer >= every)
        {
            // find the closest player, but only if he is inside the range
            QPointF me = pos() + QPointF(10, 10);
            Player* players[2] = {p1, p2};
            QPointF aim;
            qreal best = range * range;
            bool found = false;
            for (int i = 0; i < 2; i++)
            {
                if (!players[i])
                    continue;
                QPointF d = players[i]->sceneBoundingRect().center() - me;
                qreal dist = d.x() * d.x() + d.y() * d.y();
                if (dist < best && dist > 1)
                {
                    best = dist;
                    aim = d;
                    found = true;
                }
            }
            if (found)
            {
                // shoot one bullet towards him
                timer = 0;
                QGraphicsRectItem* b = new QGraphicsRectItem(0, 0, 10, 10);
                b->setBrush(QColor(255, 60, 30));
                b->setPen(QPen(Qt::black, 1));
                b->setZValue(4);
                b->setPos(me.x() - 5, me.y() - 5);
                scene()->addItem(b);
                bullets.append(b);
                speeds.append(aim * (speed / qSqrt(best)));
            }
        }
        // move every bullet and remove the ones that hit something
        for (int i = bullets.size() - 1; i >= 0; i--)
        {
            QGraphicsRectItem* b = bullets[i];
            b->setPos(b->pos() + speeds[i]);
            bool gone = false;
            if (p1 && p1->collidesWithItem(b))
            {
                p1->takeDamage(damage);
                gone = true;
            }
            if (p2 && p2->collidesWithItem(b))
            {
                p2->takeDamage(damage);
                gone = true;
            }
            QList<QGraphicsItem*> hit = scene()->collidingItems(b);
            for (int j = 0; j < hit.size(); j++)
            {
                if (dynamic_cast<Wall*>(hit[j]) && hit[j]->isVisible())
                    gone = true;
            }
            if (gone)
            {
                scene()->removeItem(b);
                delete b;
                bullets.removeAt(i);
                speeds.removeAt(i);
            }
        }
    }
    // no bullets and the timer starts again
    void reset() override
    {
        clearBullets();
        timer = 0;
    }
private:
    void clearBullets()
    {
        for (int i = 0; i < bullets.size(); i++)
        {
            if (bullets[i]->scene())
                bullets[i]->scene()->removeItem(bullets[i]);
            delete bullets[i];
        }
        bullets.clear();
        speeds.clear();
    }
    qreal speed;
    qreal range;
    int every;
    int timer;
    QList<QGraphicsRectItem*> bullets;
    QList<QPointF> speeds;
};
#endif // LEVELPUZZLES_H
