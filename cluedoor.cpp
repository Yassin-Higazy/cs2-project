#include "cluedoor.h"
#include "player.h"
#include <QFont>
#include <cmath>


const int NearDistance = 80; // the distance from the vault gate that the players have to be to open it with the clue

// creates the vault gate and the text above it that shows which clue is needed, then starts in the closed state
ClueDoor::ClueDoor(QGraphicsScene* s, int level, ClueTracker* tracker, QString clueTitle,
                   qreal x, qreal y, qreal w, qreal h, QObject* parent)
    : Puzzle(s, level, parent), tracker(tracker), clueTitle(clueTitle)
{
    gate = new VaultGate(x, y, w, h);
    scene->addItem(gate);

    clueText = new QGraphicsSimpleTextItem("Needs: " + clueTitle);
    QFont font;
    font.setPointSize(12);
    font.setBold(true);
    clueText->setFont(font);
    clueText->setBrush(QColor(240, 200, 70));
    clueText->setPos(x, y - 20);
    clueText->setZValue(6);
    scene->addItem(clueText);

    reset();
}

// called every tick, opens the gate if a player is near it and the players already have the clue from an earlier level
void ClueDoor::tick(Player* p1, Player* p2)
{
    if (solved)
        return;

    if ((playerNear(p1) || playerNear(p2)) && tracker->hasClue(clueTitle))
    {
        gate->open();
        clueText->hide();
        solved = true;
    }
}

// returns true if the distance between the player's center and the gate's center is within NearDistance
bool ClueDoor::playerNear(Player* p)
{
    if (!p)
        return false;

    QRectF playerRect = p->sceneBoundingRect();
    QRectF gateRect = gate->sceneBoundingRect();

    qreal distance = std::sqrt(std::pow(playerRect.center().x() - gateRect.center().x(), 2) +
                               std::pow(playerRect.center().y() - gateRect.center().y(), 2));

    return distance <= NearDistance;
}

// back to how it was at the start of the level: gate closed and the text showing again
void ClueDoor::reset()
{
    gate->close();
    clueText->show();
    solved = false;
}