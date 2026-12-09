#include "cluedoor.h"
#include "player.h"
#include <QFont>
#include <cmath>


const int NearDistance = 50; // the distance from the vault gate that the players have to be to open it with the clue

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

void ClueDoor::reset()
{
    gate->close();
    clueText->show();
    solved = false;
}