#include "hud.h"

HUD::HUD(QGraphicsScene* scene, Player* p1, Player* p2, QObject* parent)
    : QObject(parent)
{
    const QRectF r = scene->sceneRect();

    m_bar1 = makeBar(scene, r.left() + 50,  r.top() + 8, "P1");
    m_bar2 = makeBar(scene, r.left() + 290, r.top() + 8, "P2");

    m_levelText = scene->addSimpleText("Level 1");
    QFont f = m_levelText->font();
    f.setPointSize(11);
    f.setBold(true);
    m_levelText->setFont(f);
    m_levelText->setBrush(Qt::white);
    m_levelText->setZValue(kHudZ);
    m_levelText->setPos(r.right() - 110, r.top() + 5);

    connect(p1, &Player::healthChanged, this, [this, p1](int hp) {
        updateBar(m_bar1, hp, p1->maxHealth());
    });
    connect(p2, &Player::healthChanged, this, [this, p2](int hp) {
        updateBar(m_bar2, hp, p2->maxHealth());
    });

    updateBar(m_bar1, p1->health(), p1->maxHealth());
    updateBar(m_bar2, p2->health(), p2->maxHealth());
}

void HUD::setLevel(int n)
{
    // every level has its own place
    QString place;
    switch (n)
    {
    case 1: place = "Temple Ruins"; break;
    case 2: place = "Old Library"; break;
    case 3: place = "Sunken Cove"; break;
    case 4: place = "Old Mine"; break;
    case 5: place = "Treasure Vault"; break;
    }
    m_levelText->setText(QString("Level %1: %2").arg(n).arg(place));
    // keep the text inside the window
    m_levelText->setPos(790 - m_levelText->boundingRect().width(), 5);
}

HUD::Bar HUD::makeBar(QGraphicsScene* scene, qreal x, qreal y, const QString& name)
{
    Bar b;
    b.x = x;
    b.y = y;

    QFont font;
    font.setBold(true);
    font.setPointSize(12);
    b.label = scene->addSimpleText(name, font);
    b.label->setBrush(Qt::white);
    b.label->setPos(x - 30, y - 2);
    b.label->setZValue(kHudZ);

    b.background = scene->addRect(x, y, kBarWidth, kBarHeight,
                                  QPen(Qt::black, 2), QBrush(QColor(40, 40, 40)));
    b.background->setZValue(kHudZ);

    b.fill = scene->addRect(x, y, kBarWidth, kBarHeight,
                            QPen(Qt::NoPen), QBrush(Qt::green));
    b.fill->setZValue(kHudZ + 1);

    QFont small;
    small.setPointSize(10);
    b.value = scene->addSimpleText("100", small);
    b.value->setBrush(Qt::white);
    b.value->setPos(x + kBarWidth + 6, y);
    b.value->setZValue(kHudZ);
    return b;
}

void HUD::updateBar(Bar& bar, int hp, int maxHp)
{
    const qreal ratio = maxHp > 0 ? qreal(hp) / maxHp : 0;
    bar.fill->setRect(bar.x, bar.y, kBarWidth * ratio, kBarHeight);
    if (ratio > 0.6)      bar.fill->setBrush(QColor(60, 200, 80));
    else if (ratio > 0.3) bar.fill->setBrush(QColor(230, 200, 40));
    else                  bar.fill->setBrush(QColor(220, 50, 50));
    bar.value->setText(QString::number(hp));
}
