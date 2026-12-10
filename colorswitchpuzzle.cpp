#include "colorswitchpuzzle.h"
#include "player.h"
#include <QGraphicsSimpleTextItem>
#include <QBrush>
#include <QPen>
#include <QFont>

const QColor ColorSwitchPuzzle::BLUE(60, 110, 210);
const QColor ColorSwitchPuzzle::GOLD(240, 200, 60);
const QColor ColorSwitchPuzzle::SILVER(200, 205, 215);
const QColor ColorSwitchPuzzle::RED(190, 60, 50);

const QColor MISTAKE(230, 40, 30);
const QColor LIGHT_OFF(70, 55, 40);
const int TILE_SIZE = 44;
const int TILE_GAP = 56;
const int FLASH_TICKS = 30;

ColorSwitchPuzzle::ColorSwitchPuzzle(QGraphicsScene* s, int level, qreal x, qreal y,
                                     QList<QColor> order, QString hint,
                                     Clue clue, qreal clueX, qreal clueY,
                                     int ticks, QObject* parent)
    : Puzzle(s, level, parent)
{
    palette << BLUE << GOLD << SILVER << RED;
    correctOrder = order;
    switchTicks = ticks;
    wrongDamage = 10 + level * 2;   // later levels hurt more

    // one tile per colour in a row
    for (int i = 0; i < palette.size(); i++) {
        PressurePlate* tile = new PressurePlate(x + i * TILE_GAP, y, TILE_SIZE, TILE_SIZE);
        scene->addItem(tile);
        tiles.append(tile);
    }

    makeHintPanel(x, y - 62, hint);

    clueChest = new CluePickup(clueX, clueY, 28, 22, clue);
    scene->addItem(clueChest);

    reset();
}

// plaque above the tiles with the hint and one light per step
void ColorSwitchPuzzle::makeHintPanel(qreal x, qreal y, QString hint)
{
    qreal width = (palette.size() - 1) * TILE_GAP + TILE_SIZE;
    QGraphicsRectItem* panel = scene->addRect(0, 0, width, 50,
                                              QPen(QColor(80, 60, 40), 3), QColor(175, 150, 110));
    panel->setPos(x, y);
    panel->setZValue(1);

    QFont small;
    small.setPointSize(8);
    small.setBold(true);
    QGraphicsSimpleTextItem* text = new QGraphicsSimpleTextItem(hint, panel);
    text->setFont(small);
    text->setBrush(QColor(70, 45, 25));
    text->setPos((width - text->boundingRect().width()) / 2, 5);

    qreal lightsWidth = correctOrder.size() * 18 - 6;
    for (int i = 0; i < correctOrder.size(); i++) {
        QGraphicsRectItem* light = new QGraphicsRectItem(0, 0, 12, 12, panel);
        light->setPos((width - lightsWidth) / 2 + i * 18, 28);
        light->setPen(QPen(QColor(50, 35, 20), 1));
        progressLights.append(light);
    }
}

// every colour is always on exactly one tile
QColor ColorSwitchPuzzle::colorOf(int i) const
{
    return palette[(i + shift) % palette.size()];
}

void ColorSwitchPuzzle::paintTiles()
{
    for (int i = 0; i < tiles.size(); i++)
        tiles[i]->setColors(colorOf(i), colorOf(i).lighter(130));
}

void ColorSwitchPuzzle::tick(Player* p1, Player* p2)
{
    if (solved) {
        if (clueChest->checkPlayers(p1, p2))
            emit clueEarned(clueChest->getClue());
        return;
    }

    // tiles stay red for a bit after a mistake
    if (flashTicks > 0) {
        flashTicks--;
        if (flashTicks == 0)
            paintTiles();
    }

    // move the colours one tile along
    tickCounter++;
    if (tickCounter % switchTicks == 0) {
        shift++;
        if (flashTicks == 0)
            paintTiles();
    }

    for (int i = 0; i < tiles.size(); i++) {
        tiles[i]->checkPlayers(p1, p2);

        if (!tiles[i]->justPressed() || flashTicks > 0)
            continue;

        if (colorOf(i) == correctOrder[currentStep]) {
            currentStep++;
            updateProgress();
            if (currentStep == correctOrder.size()) {
                solved = true;
                clueChest->setActive(true);
            }
        } else {
            if (p1 && p1->collidesWithItem(tiles[i]))
                wrongStep(p1);
            else if (p2)
                wrongStep(p2);
        }
    }
}

void ColorSwitchPuzzle::wrongStep(Player* who)
{
    who->takeDamage(wrongDamage);
    currentStep = 0;
    updateProgress();

    flashTicks = FLASH_TICKS;
    for (int i = 0; i < tiles.size(); i++)
        tiles[i]->setColors(MISTAKE, MISTAKE);
}

void ColorSwitchPuzzle::updateProgress()
{
    for (int i = 0; i < progressLights.size(); i++) {
        if (i < currentStep)
            progressLights[i]->setBrush(correctOrder[i]);
        else
            progressLights[i]->setBrush(LIGHT_OFF);
    }
}

void ColorSwitchPuzzle::reset()
{
    solved = false;
    currentStep = 0;
    tickCounter = 0;
    shift = 0;
    flashTicks = 0;
    for (int i = 0; i < tiles.size(); i++)
        tiles[i]->reset();
    paintTiles();
    updateProgress();
    clueChest->reset();
}
