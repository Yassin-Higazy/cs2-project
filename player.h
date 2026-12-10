#ifndef PLAYER_H
#define PLAYER_H

#include <QObject>
#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QPainterPath>
#include <QPixmap>
#include <QSet>
#include <QVector>
#include <QList>
#include <algorithm>
#include "wall.h"

// one of the two explorers (moved here from main.cpp without changes)
class Player : public QObject, public QGraphicsPixmapItem
{
    Q_OBJECT

public:
    enum Facing { Down = 0, Left = 1, Right = 2, Up = 3 };

    Player(int id, QPointF spawn, const QString& spritePath, QObject* parent = nullptr);

    void setKeys(int up, int down, int left, int right);
    void setSpawn(QPointF spawn) { m_spawn = spawn; }

    int  id() const        { return m_id; }
    int  health() const    { return m_health; }
    int  maxHealth() const { return m_maxHealth; }

    void update(const QSet<int>& keys);

    void takeDamage(int amount);

    void reset();

    QPainterPath shape() const override;

signals:
    void healthChanged(int newHealth);
    void died();

private:
    int m_id;

    int     m_keyUp = 0, m_keyDown = 0, m_keyLeft = 0, m_keyRight = 0;
    qreal   m_speed = 3;
    QPointF m_spawn;

    int m_health = 100;
    int m_maxHealth = 100;
    int m_damageCooldown = 0;
    static constexpr int kDamageCooldownTicks = 30;

    QVector<QPixmap> m_frames[4];
    Facing m_facing = Down;
    int    m_frameIndex = 0;
    int    m_frameCounter = 0;
    static constexpr int kTicksPerFrame = 6;
    static constexpr int kFrameW = 32, kFrameH = 32, kFramesPerRow = 3;

    void loadFrames(const QString& spritePath);

    bool tryMove(qreal dx, qreal dy);

    void advanceAnimation(bool moving);

    void updateBlink();
};

#endif
