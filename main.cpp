#include <QApplication>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QFocusEvent>
#include <QPainterPath>
#include <QPixmap>
#include <QTimer>
#include <QSet>
#include <QVector>
#include <QList>
#include <QBrush>
#include <QPen>
#include <QFont>
#include <algorithm>

#include "wall.h"
#include "player.h"
#include "clue.h"
#include "cluetracker.h"
#include "cluehud.h"
#include "puzzle.h"
#include "twinsealspuzzle.h"
#include "glyphfloorpuzzle.h"
#include "hazard.h"
#include "spiketrap.h"
#include "levelpuzzles.h"

class GameView : public QGraphicsView
{
    Q_OBJECT

public:
    explicit GameView(QGraphicsScene* scene, QWidget* parent = nullptr)
        : QGraphicsView(scene, parent)
    {
        setFocusPolicy(Qt::StrongFocus);
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    }

    const QSet<int>& pressedKeys() const { return m_pressedKeys; }

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent* e) override
    {
        emit clicked();
        QGraphicsView::mousePressEvent(e);
    }

    void keyPressEvent(QKeyEvent* e) override
    {
        if (e->isAutoRepeat())
            return;
        m_pressedKeys.insert(e->key());
    }

    void keyReleaseEvent(QKeyEvent* e) override
    {
        if (e->isAutoRepeat())
            return;
        m_pressedKeys.remove(e->key());
    }

    void focusOutEvent(QFocusEvent* e) override
    {
        m_pressedKeys.clear();
        QGraphicsView::focusOutEvent(e);
    }

private:
    QSet<int> m_pressedKeys;
};

class HUD : public QObject
{
    Q_OBJECT

public:
    HUD(QGraphicsScene* scene, Player* p1, Player* p2, QObject* parent = nullptr)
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

    void setLevel(int n)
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

private:
    struct Bar {
        QGraphicsRectItem*       background = nullptr;
        QGraphicsRectItem*       fill       = nullptr;
        QGraphicsSimpleTextItem* label      = nullptr;
        QGraphicsSimpleTextItem* value      = nullptr;
        qreal x = 0, y = 0;
    };

    static constexpr qreal kBarWidth  = 150;
    static constexpr qreal kBarHeight = 14;
    static constexpr qreal kHudZ      = 100;

    Bar m_bar1;
    Bar m_bar2;
    QGraphicsSimpleTextItem* m_levelText = nullptr;

    Bar makeBar(QGraphicsScene* scene, qreal x, qreal y, const QString& name)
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

    void updateBar(Bar& bar, int hp, int maxHp)
    {
        const qreal ratio = maxHp > 0 ? qreal(hp) / maxHp : 0;
        bar.fill->setRect(bar.x, bar.y, kBarWidth * ratio, kBarHeight);
        if (ratio > 0.6)      bar.fill->setBrush(QColor(60, 200, 80));
        else if (ratio > 0.3) bar.fill->setBrush(QColor(230, 200, 40));
        else                  bar.fill->setBrush(QColor(220, 50, 50));
        bar.value->setText(QString::number(hp));
    }
};

class Level : public QObject
{
    Q_OBJECT

public:
    Level(QGraphicsScene* scene, int number, QObject* parent = nullptr)
        : QObject(parent), m_scene(scene), m_number(number) {}

    void build()
    {
        struct R { qreal x, y, w, h; };
        // the outer walls are the same in every level
        QList<R> rects;
        rects << R{0, 32, 800, 16} << R{0, 584, 800, 16}
              << R{0, 32, 16, 568} << R{784, 32, 16, 568};

        // the inner walls change with the level
        switch (m_number)
        {
        case 1:
            rects << R{160, 120, 16, 360} << R{160, 120, 240, 16}
                  << R{320, 260, 300, 16} << R{480, 380, 16, 204}
                  << R{620, 120, 16, 200} << R{260, 440, 140, 16};
            break;
        case 2:
            // three long bars, the gaps swap sides so you zigzag up
            rects << R{16, 440, 560, 16} << R{224, 300, 560, 16}
                  << R{16, 170, 560, 16};
            break;
        case 3:
            // three tall walls, the gaps swap between bottom and top
            rects << R{200, 48, 16, 420} << R{400, 164, 16, 420}
                  << R{600, 48, 16, 420};
            break;
        case 4:
            // two gates in the middle and a small chamber around the exit
            rects << R{250, 48, 16, 250} << R{250, 400, 16, 184}
                  << R{500, 48, 16, 150} << R{500, 300, 16, 284}
                  << R{640, 150, 144, 16};
            break;
        case 5:
            // the vault chamber in the middle and two barriers
            rects << R{300, 150, 200, 16} << R{300, 150, 16, 150}
                  << R{484, 150, 16, 150} << R{200, 300, 16, 284}
                  << R{650, 200, 16, 384};
            break;
        }
        for (const R& r : std::as_const(rects))

        {
            Wall* w = new Wall(r.x, r.y, r.w, r.h);
            m_scene->addItem(w);
            m_walls.append(w);
        }
        m_exit = m_scene->addRect(700, 60, 60, 60, QPen(QColor(30, 110, 40), 2), QBrush(QColor(80, 200, 100)));
        m_exit->setZValue(1);
    }

    void setPlayers(Player* p1, Player* p2) { m_p1 = p1; m_p2 = p2; }

    int     number() const       { return m_number; }
    QPointF spawnP1() const      { return m_spawn1; }
    QPointF spawnP2() const      { return m_spawn2; }
    int     restartCount() const { return m_restartCount; }

    void setClueTotal(int n) { m_cluesTotal = n; }
    void clueFound()         { ++m_cluesFound; }
    bool allCluesFound() const { return m_cluesFound >= m_cluesTotal; }

    bool bothAtExit() const
    {
        if (!m_p1 || !m_p2 || !m_exit)
            return false;
        return m_p1->collidesWithItem(m_exit) && m_p2->collidesWithItem(m_exit);
    }

    void checkExit()
    {
       if (m_number < 5 && allCluesFound() && bothAtExit())
            emit levelComplete();
    }

    void nextLevel()
    {
        for (QGraphicsItem* w : m_walls)
        {
            m_scene->removeItem(w);
            delete w;
        }
        m_walls.clear();
        m_scene->removeItem(m_exit);
        delete m_exit;
        m_exit = nullptr;

        ++m_number;
        m_cluesFound = 0;
        m_cluesTotal = 0;
        build();

        if (m_p1) m_p1->reset();
        if (m_p2) m_p2->reset();
    }

public slots:
    void restart()
    {
        ++m_restartCount;
        m_cluesFound = 0;
        if (m_p1) m_p1->reset();
        if (m_p2) m_p2->reset();
        emit restarted();
    }

signals:
    void restarted();
    void levelComplete();

private:
    QGraphicsScene* m_scene;
    int m_number;
    Player* m_p1 = nullptr;
    Player* m_p2 = nullptr;
    QPointF m_spawn1{60, 520};
    QPointF m_spawn2{110, 520};
    int m_restartCount = 0;
    QGraphicsRectItem* m_exit = nullptr;
    int m_cluesFound = 0;
    int m_cluesTotal = 0;
    QList<QGraphicsItem*> m_walls;
};

class Game : public QObject
{
    Q_OBJECT

public:
    explicit Game(QObject* parent = nullptr)
        : QObject(parent)
    {
        m_scene = new QGraphicsScene(0, 0, 800, 600, this);
        m_scene->setBackgroundBrush(QColor(194, 170, 120));
        m_view = new GameView(m_scene);
        m_view->setFixedSize(804, 604);
        m_view->setWindowTitle("The Lost Expedition");

        m_level = new Level(m_scene, 1, this);
        m_level->build();

        m_player1 = new Player(1, m_level->spawnP1(), ":/sprites/explorer1.png", this);
        m_player1->setKeys(Qt::Key_W, Qt::Key_S, Qt::Key_A, Qt::Key_D);
        m_scene->addItem(m_player1);

        m_player2 = new Player(2, m_level->spawnP2(), ":/sprites/explorer2.png", this);
        m_player2->setKeys(Qt::Key_Up, Qt::Key_Down, Qt::Key_Left, Qt::Key_Right);
        m_scene->addItem(m_player2);

        m_level->setPlayers(m_player1, m_player2);

        connect(m_player1, &Player::died, m_level, &Level::restart, Qt::QueuedConnection);
        connect(m_player2, &Player::died, m_level, &Level::restart, Qt::QueuedConnection);

        m_hud = new HUD(m_scene, m_player1, m_player2, this);
        m_hud->setLevel(m_level->number());

        // puzzles, traps and clues
        m_clues = new ClueTracker(this);
        m_clueHud = new ClueHUD(m_scene, m_clues, this);

        loadLevelContent(1);

        // on restart the traps start over and level 1 clues are lost
        connect(m_level, &Level::restarted, this, [this]() {
            for (int i = 0; i < m_hazards.size(); i++)
                m_hazards[i]->reset();
            m_clues->removeLevelClues(m_level->number());
        });

        connect(&m_timer, &QTimer::timeout, this, &Game::tick);
        m_startText = m_scene->addSimpleText("Click to start");
        m_startText->setBrush(QColor(60, 40, 20));
        m_startText->setFont(QFont("Arial", 32, QFont::Bold));
        m_startText->setZValue(50);
        m_startText->setPos((800 - m_startText->boundingRect().width()) / 2, 270);
        // the story, shown on the start screen
        m_startText->setText("THE LOST EXPEDITION\n\nTwo explorers follow an old map to a vault\nburied deep under the desert.\nEvery place on the way hides a clue.\nWork together, find them all,\nand open the vault.\n\nClick to start");
        m_startText->setFont(QFont("Arial", 16, QFont::Bold));
        m_startText->setPos((800 - m_startText->boundingRect().width()) / 2,
                            (600 - m_startText->boundingRect().height()) / 2);
        // a solid panel behind the story so the text is easy to read
        QGraphicsRectItem* panel = new QGraphicsRectItem(m_startText->boundingRect().adjusted(-20, -15, 20, 15), m_startText);
        panel->setBrush(QColor(240, 225, 190));
        panel->setPen(QPen(QColor(60, 40, 20), 3));
        panel->setFlag(QGraphicsItem::ItemStacksBehindParent);

        connect(m_view, &GameView::clicked, this, &Game::beginGame);
        connect(m_level, &Level::levelComplete, this, &Game::finishLevel);
        connect(m_view, &GameView::clicked, this, &Game::goNext);
    }

    ~Game() override { delete m_view; }

    void start()
    {
        m_view->show();
        m_view->setFocus();
    }

    Player* player1() const { return m_player1; }
    Player* player2() const { return m_player2; }
    Level*  level()   const { return m_level; }

public slots:
    void beginGame()
    {
        if (m_started)
            return;
        m_started = true;
        m_scene->removeItem(m_startText);
        delete m_startText;
        m_startText = nullptr;
        m_timer.start(16);
        m_view->setFocus();
    }
    void tick()
    {
        const QSet<int>& keys = m_view->pressedKeys();
        m_player1->update(keys);
        m_player2->update(keys);
        for (int i = 0; i < m_puzzles.size(); i++)
            m_puzzles[i]->tick(m_player1, m_player2);
        for (int i = 0; i < m_hazards.size(); i++)
            m_hazards[i]->tick(m_player1, m_player2);
        m_clueHud->step(keys);
        m_level->checkExit();
        // touching the treasure only works once we have every clue
        if (m_treasure && !m_waitingNext && hasAllClues()
            && (m_player1->collidesWithItem(m_treasure) || m_player2->collidesWithItem(m_treasure)))
            finishLevel();
        // press N to skip the level (for the demo)
        if (keys.contains(Qt::Key_N) && !m_waitingNext)
            finishLevel();
    }



    void finishLevel()
    {
        m_timer.stop();
        QString msg = "Level " + QString::number(m_level->number()) + " Complete!\nClick to continue";
        if (m_level->number() == 5)
            msg = "Congratulations!\nYou found the treasure!\nClick to exit";
        m_doneText = m_scene->addSimpleText(msg);
        m_doneText->setBrush(QColor(60, 40, 20));
        m_doneText->setFont(QFont("Arial", 32, QFont::Bold));
        m_doneText->setZValue(50);
        m_doneText->setPos((800 - m_doneText->boundingRect().width()) / 2, 270);
        m_waitingNext = true;
    }

    void goNext()
    {
        if (!m_waitingNext)
            return;
        m_waitingNext = false;
        if (m_level->number() == 5)
        {
            QCoreApplication::quit();
            return;
        }
        m_scene->removeItem(m_doneText);
        delete m_doneText;
        m_doneText = nullptr;
        m_level->nextLevel();
        clearLevelContent();
        loadLevelContent(m_level->number());
        m_hud->setLevel(m_level->number());
        m_timer.start(16);
        m_view->setFocus();
    }

private:
    // removes the puzzles and hazards of the level we just finished
    void clearLevelContent()
    {
        qDeleteAll(m_puzzles);
        m_puzzles.clear();
        m_hazards.clear();   // the hazards get deleted with the other items below
        qDeleteAll(m_levelItems);
        m_levelItems.clear();
        m_treasure = nullptr;
    }

    // the treasure only opens when the team has every clue
    bool hasAllClues()
    {
        return m_clues->count() >=10;
    }
    // adds one solid wall to the scene (used for the small closets)
    void addWall(qreal x, qreal y, qreal w, qreal h)
    {
        m_scene->addItem(new Wall(x, y, w, h));
    }
    // builds the puzzles and hazards of one level
    void loadLevelContent(int n)
    {
        // remember what is in the scene now, so we know later which items are new
        QList<QGraphicsItem*> before = m_scene->items();
        // every level has its own background colour
        switch (n)
        {
        case 1: m_scene->setBackgroundBrush(QColor(194, 170, 120)); break;
        case 2: m_scene->setBackgroundBrush(QColor(170, 140, 110)); break;
        case 3: m_scene->setBackgroundBrush(QColor(120, 170, 190)); break;
        case 4: m_scene->setBackgroundBrush(QColor(120, 110, 105)); break;
        case 5: m_scene->setBackgroundBrush(QColor(190, 150, 70)); break;
        }

        if (n == 1)
        {
            m_puzzles.append(new TwinSealsPuzzle(m_scene, 1, this));
            m_puzzles.append(new GlyphFloorPuzzle(m_scene, 1, this));
            m_level->setClueTotal(2);

            // spike traps in two corridors, the second one is half a cycle behind
            m_hazards.append(new SpikeTrap(296, 456, 48, 128, 10, 0));
            m_hazards.append(new SpikeTrap(548, 280, 48, 112, 10, 75));
        }
        // levels 2 to 5 get their puzzles and hazards here later
        if (n == 2)
        {
            // top left closet: one player holds the plate, the other takes the chest
            m_puzzles.append(new HoldDoorPuzzle(m_scene, 2, QPointF(600, 110), QRectF(560, 48, 16, 122),
                                                QPointF(300, 100), Clue("Ink Page", "The scholar hid his notes where the shelves meet.", 2), this));

            // small closet at the bottom, the pad only works if we have the Vault Tablet from level 1
            addWall(380, 520, 100, 16);
            addWall(464, 536, 16, 48);
            m_puzzles.append(new ClueLockPuzzle(m_scene, 2, m_clues, "Vault Tablet", QPointF(300, 470),
                                                QRectF(380, 536, 16, 48), QPointF(415, 550), Clue("Old Map", "The way out is where the shelves end.", 2), this));
            m_level->setClueTotal(2);

            // a trap that moves up and down in the middle corridor
            m_hazards.append(new PatrolHazard(400, 322, 30, 30, 10, 400, 408, 1.5));
        }
        if (n == 3)
        {
            // collect the three relics, then the chest shows up
            QList<QPointF> relics;
            relics << QPointF(90, 250) << QPointF(300, 250) << QPointF(500, 300);
            m_puzzles.append(new RelicHuntPuzzle(m_scene, 3, relics, QPointF(480, 520),
                                                 Clue("Tide Carving", "The tide hides the way where the water is deepest.", 3), this));

            // bottom right closet, one player holds the plate while the other goes in
            addWall(680, 480, 104, 16);
            m_puzzles.append(new HoldDoorPuzzle(m_scene, 3, QPointF(640, 300), QRectF(680, 496, 16, 88),
                                                QPointF(730, 540), Clue("Shell Key", "A shell opens what the sea locked.", 3), this));
            m_level->setClueTotal(2);

            // a trap that slides left and right in the second corridor
            m_hazards.append(new PatrolHazard(220, 300, 40, 20, 10, 350, 300, 2));
        }
        if (n == 4)
        {
            // top left closet, plate and door
            addWall(16, 150, 140, 16);
            m_puzzles.append(new HoldDoorPuzzle(m_scene, 4, QPointF(80, 260), QRectF(140, 48, 16, 102),
                                                QPointF(60, 90), Clue("Miner's Key", "The mine only opens for the one who holds the key.", 4), this));

            // bottom closet, the pad needs the Ink Page from level 2
            addWall(380, 500, 120, 16);
            m_puzzles.append(new ClueLockPuzzle(m_scene, 4, m_clues, "Ink Page", QPointF(300, 440),
                                                QRectF(380, 516, 16, 68), QPointF(430, 540), Clue("Old Lantern", "Light shows what the dark mine hides.", 4), this));
            m_level->setClueTotal(2);

            // a trap that slides left and right near the exit
            m_hazards.append(new PatrolHazard(530, 225, 30, 30, 10, 740, 225, 2));
            // a faster trap going up and down in the first room
            m_hazards.append(new PatrolHazard(150, 200, 30, 30, 10, 150, 480, 2.5));
            // a turret at the top of the middle room shooting down
            m_hazards.append(new Turret(300, 52, 0, 1, 90, 3, 10));
            // a turret near the exit shooting left along the top
            m_hazards.append(new Turret(764, 100, -1, 0, 100, 3, 10));
        }

        if (n == 5)
        {
            // the treasure sits inside the vault chamber
            m_treasure = m_scene->addRect(370, 220, 60, 40, QPen(QColor(120, 80, 0), 3), QBrush(QColor(240, 200, 40)));
            m_treasure->setZValue(1);
            // relics lying around, taking all of them makes the chest appear
            QList<QPointF> relics;
            relics << QPointF(100, 350) << QPointF(300, 500) << QPointF(580, 450) << QPointF(450, 350);
            m_puzzles.append(new RelicHuntPuzzle(m_scene, 5, relics, QPointF(400, 540),
                                                 Clue("Golden Idol", "The idol shows the way into the vault.", 5), this));

            // right side closet, plate and door
            addWall(720, 480, 64, 16);
            m_puzzles.append(new HoldDoorPuzzle(m_scene, 5, QPointF(680, 300), QRectF(720, 496, 16, 88),
                                                QPointF(745, 540), Clue("Vault Seal", "Only the seal can open the treasure.", 5), this));

            // a trap sliding along the lower hall
            m_hazards.append(new PatrolHazard(230, 420, 36, 36, 10, 610, 420, 2.5));
            // a second trap going up and down in the middle of the hall
            m_hazards.append(new PatrolHazard(560, 310, 30, 30, 10, 560, 560, 3));
            // a trap guarding the plate on the right side
            m_hazards.append(new PatrolHazard(740, 210, 30, 30, 10, 740, 440, 2.5));
            // a turret at the top shooting down, and one in the hall shooting left
            m_hazards.append(new Turret(410, 52, 0, 1, 80, 4, 10));
            m_hazards.append(new Turret(632, 380, -1, 0, 100, 3.5, 10));
        }

        for (int i = 0; i < m_hazards.size(); i++)
            m_scene->addItem(m_hazards[i]);

        // every new item without a parent in the scene belongs to this level
        QList<QGraphicsItem*> after = m_scene->items();
        for (int i = 0; i < after.size(); i++)
        {
            if (!before.contains(after[i]) && after[i]->parentItem() == nullptr)
                m_levelItems.append(after[i]);
        }

        // a clue goes to the tracker and counts for the level exit
        for (int i = 0; i < m_puzzles.size(); i++)
        {
            connect(m_puzzles[i], &Puzzle::clueEarned, m_clues, &ClueTracker::addClue);
            connect(m_puzzles[i], &Puzzle::clueEarned, m_level, &Level::clueFound);
            connect(m_level, &Level::restarted, m_puzzles[i], &Puzzle::reset);
        }
    }
    QGraphicsScene* m_scene   = nullptr;
    GameView*       m_view    = nullptr;
    Player*         m_player1 = nullptr;
    Player*         m_player2 = nullptr;
    Level*          m_level   = nullptr;
    HUD*            m_hud     = nullptr;
    QGraphicsRectItem* m_treasure = nullptr;
    ClueTracker*    m_clues   = nullptr;
    QList<Puzzle*>  m_puzzles;
    QList<Hazard*>  m_hazards;
    QList<QGraphicsItem*> m_levelItems;   // everything the puzzles and hazards add to the scene
    ClueHUD*        m_clueHud = nullptr;
    QTimer          m_timer;
    QGraphicsSimpleTextItem* m_startText = nullptr;
    bool            m_started = false;
    QGraphicsSimpleTextItem* m_doneText = nullptr;
    bool            m_waitingNext = false;
};

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    Game game;
    game.start();

    return app.exec();
}

#include "main.moc"
