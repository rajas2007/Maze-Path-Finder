#include "ControlPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QAbstractItemView>

namespace {
QFrame* createSectionCard(QWidget *parent, const QString &title, QVBoxLayout **outLayout)
{
    QFrame *card = new QFrame(parent);
    card->setProperty("role", "card");
    QVBoxLayout *layout = new QVBoxLayout(card);
    layout->setContentsMargins(12, 9, 12, 9);
    layout->setSpacing(6);

    QLabel *header = new QLabel(title, card);
    header->setProperty("role", "sectionHeader");
    layout->addWidget(header);

    *outLayout = layout;
    return card;
}
}

ControlPanel::ControlPanel(QWidget *parent)
    : QWidget(parent),
      selectedAlgorithm(AlgorithmType::BFS),
      compactMode(false),
      algoExpandedInCompact(false)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(9);

    // 1. Direct Selectable Algorithm Options (Full on Maze tab, compact on other tabs)
    QVBoxLayout *algoLayout = nullptr;
    QFrame *algoCard = createSectionCard(this, "ALGORITHM", &algoLayout);

    // Compact summary row (only shown when visiting non-Maze tabs)
    algoCompactWidget = new QWidget(algoCard);
    QHBoxLayout *compactAlgoRow = new QHBoxLayout(algoCompactWidget);
    compactAlgoRow->setContentsMargins(0, 0, 0, 0);
    compactAlgoRow->setSpacing(8);

    compactAlgoLabel = new QLabel(getAlgorithmName(selectedAlgorithm), algoCompactWidget);
    compactAlgoLabel->setProperty("role", "accentValue");
    btnToggleAlgoExpand = new QPushButton("Change", algoCompactWidget);
    btnToggleAlgoExpand->setProperty("variant", "subtle");

    compactAlgoRow->addWidget(compactAlgoLabel);
    compactAlgoRow->addStretch();
    compactAlgoRow->addWidget(btnToggleAlgoExpand);
    algoLayout->addWidget(algoCompactWidget);

    // Full 9-button grid (default on Maze tab)
    algoFullWidget = new QWidget(algoCard);
    QVBoxLayout *algoFullLayout = new QVBoxLayout(algoFullWidget);
    algoFullLayout->setContentsMargins(0, 0, 0, 0);

    algoButtonGroup = new QButtonGroup(this);
    algoButtonGroup->setExclusive(true);

    QGridLayout *algoGrid = new QGridLayout();
    algoGrid->setSpacing(6);

    struct AlgoOption {
        AlgorithmType type;
        const char *label;
        const char *tooltip;
        int row;
        int col;
        int colSpan;
    };

    const AlgoOption options[] = {
        {AlgorithmType::BFS,              "BFS",               "Breadth-First Search — Minimum moves (unweighted)",             0, 0, 1},
        {AlgorithmType::Dijkstra,         "Dijkstra",          "Dijkstra — Minimum weighted terrain cost",                      0, 1, 1},
        {AlgorithmType::DFS,              "DFS",               "Depth-First Search — Recursive exploration with backtracking",  1, 0, 1},
        {AlgorithmType::AStar,            "A* (g + h)",        "A* — Optimal cost using Manhattan heuristic h",                 1, 1, 1},
        {AlgorithmType::GreedyBestFirst,  "Greedy (h)",        "Greedy Best-First — Priority = Manhattan distance h only",      2, 0, 1},
        {AlgorithmType::BellmanFord,      "Bellman-Ford",      "Bellman-Ford — Edge relaxation up to V-1 passes (early exit)",  2, 1, 1},
        {AlgorithmType::IDDFS,            "IDDFS",             "Iterative Deepening DFS — Depth-limited min-move search",       3, 0, 1},
        {AlgorithmType::BidirectionalBFS, "Bidirectional BFS", "Bidirectional BFS — Dual-end level-by-level shortest moves",    3, 1, 1}
    };

    for (const auto &opt : options)
    {
        QPushButton *btn = new QPushButton(opt.label, algoFullWidget);
        btn->setCheckable(true);
        btn->setProperty("role", "algoOption");
        btn->setToolTip(opt.tooltip);
        if (opt.type == selectedAlgorithm)
            btn->setChecked(true);

        algoButtonGroup->addButton(btn, static_cast<int>(opt.type));
        algoGrid->addWidget(btn, opt.row, opt.col, 1, opt.colSpan);
    }

    algoFullLayout->addLayout(algoGrid);
    algoLayout->addWidget(algoFullWidget);
    mainLayout->addWidget(algoCard);

    // 2. Maze Preset Card
    QVBoxLayout *mazeLayout = nullptr;
    QFrame *mazeCard = createSectionCard(this, "MAZE PRESET", &mazeLayout);

    mazePresetComboBox = new QComboBox(mazeCard);
    mazePresetComboBox->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    mazePresetComboBox->setMinimumContentsLength(14);
    mazePresetComboBox->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    mazePresetComboBox->view()->setMinimumWidth(335);
    mazePresetComboBox->addItem("Sample 7x7 Maze (Baseline)", 0);
    mazePresetComboBox->addItem("Cost Challenge 7x7 (Hazards)", 1);
    mazePresetComboBox->addItem("Open 8x8 Grid (Multi-Path)", 2);
    mazePresetComboBox->addItem("Unsolvable Maze (Blocked)", 3);
    mazePresetComboBox->addItem("Algorithm Showcase 9x9 (All 8 Compared)", 4);
    mazePresetComboBox->addItem("Best for A* (Heuristic Detour 7x8)", 5);
    mazePresetComboBox->addItem("Best for Dijkstra (Min-Heap Cost 7x8)", 6);
    mazePresetComboBox->addItem("Best for Bellman-Ford (Pass-1 Relax 7x8)", 7);
    mazePresetComboBox->addItem("Best for Greedy Best-First (h-Sprint 7x8)", 8);
    mazePresetComboBox->addItem("Best for Bidirectional BFS (Dual-End 7x8)", 9);
    mazePresetComboBox->addItem("Best for DFS (Up-First Corridor 7x7)", 10);
    mazePresetComboBox->addItem("BFS Level-Order Showcase (7x8 Trap)", 11);
    mazePresetComboBox->addItem("IDDFS Depth-Trap Showcase (7x8 Spiral)", 12);
    mazeLayout->addWidget(mazePresetComboBox);
    mainLayout->addWidget(mazeCard);

    // 3. Playback Controls Card (Full on Maze tab, compact 1-row bar on other tabs)
    QVBoxLayout *controlLayout = nullptr;
    QFrame *controlCard = createSectionCard(this, "EXECUTION & PLAYBACK", &controlLayout);

    // Compact 1-row playback bar
    playbackCompactWidget = new QWidget(controlCard);
    QHBoxLayout *compactPbRow = new QHBoxLayout(playbackCompactWidget);
    compactPbRow->setContentsMargins(0, 0, 0, 0);
    compactPbRow->setSpacing(6);

    btnCompactRun = new QPushButton("Run", playbackCompactWidget);
    btnCompactRun->setProperty("variant", "primary");
    btnCompactReset = new QPushButton("Reset", playbackCompactWidget);
    btnCompactReset->setProperty("variant", "rose");

    compactPbRow->addWidget(btnCompactRun, 1);
    compactPbRow->addWidget(btnCompactReset, 1);
    controlLayout->addWidget(playbackCompactWidget);

    // Full playback controls
    playbackFullWidget = new QWidget(controlCard);
    QVBoxLayout *pbFullLayout = new QVBoxLayout(playbackFullWidget);
    pbFullLayout->setContentsMargins(0, 0, 0, 0);
    pbFullLayout->setSpacing(6);

    btnRun = new QPushButton("Run Instant", playbackFullWidget);
    btnRun->setProperty("variant", "primary");
    btnRun->setMinimumHeight(30);
    pbFullLayout->addWidget(btnRun);

    QGridLayout *btnGrid = new QGridLayout();
    btnGrid->setSpacing(6);

    btnAnimate = new QPushButton("Animate", playbackFullWidget);
    btnAnimate->setProperty("variant", "accent");

    btnStep = new QPushButton("Step", playbackFullWidget);
    btnStep->setProperty("variant", "amber");

    btnPause = new QPushButton("Pause", playbackFullWidget);
    btnPause->setEnabled(false);
    btnPause->setProperty("variant", "amber");

    btnStop = new QPushButton("Stop", playbackFullWidget);
    btnStop->setEnabled(false);
    btnStop->setProperty("variant", "rose");

    btnGrid->addWidget(btnAnimate, 0, 0);
    btnGrid->addWidget(btnStep, 0, 1);
    btnGrid->addWidget(btnPause, 1, 0);
    btnGrid->addWidget(btnStop, 1, 1);
    pbFullLayout->addLayout(btnGrid);

    btnReset = new QPushButton("Reset Board", playbackFullWidget);
    btnReset->setProperty("variant", "rose");
    pbFullLayout->addWidget(btnReset);

    // Speed Slider
    QHBoxLayout *speedHeader = new QHBoxLayout();
    QLabel *speedLabel = new QLabel("Animation Speed", playbackFullWidget);
    speedLabel->setProperty("role", "caption");
    speedValueLabel = new QLabel("60 ms / step", playbackFullWidget);
    speedValueLabel->setProperty("role", "accentValue");
    speedHeader->addWidget(speedLabel);
    speedHeader->addStretch();
    speedHeader->addWidget(speedValueLabel);
    pbFullLayout->addSpacing(2);
    pbFullLayout->addLayout(speedHeader);

    speedSlider = new QSlider(Qt::Horizontal, playbackFullWidget);
    speedSlider->setRange(10, 300);
    speedSlider->setValue(60);
    pbFullLayout->addWidget(speedSlider);

    controlLayout->addWidget(playbackFullWidget);
    mainLayout->addWidget(controlCard);

    // 4. Route Storage Card
    QVBoxLayout *storageLayout = nullptr;
    QFrame *storageCard = createSectionCard(this, "ROUTE STORAGE", &storageLayout);
    btnSaveRoute = new QPushButton("Save Route to History", storageCard);
    btnSaveRoute->setProperty("variant", "emerald");
    storageLayout->addWidget(btnSaveRoute);
    mainLayout->addWidget(storageCard);

    updateCompactVisibility();

    // Signal connections
#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(algoButtonGroup, &QButtonGroup::idClicked,
            this, &ControlPanel::onAlgorithmButtonClicked);
#else
    connect(algoButtonGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &ControlPanel::onAlgorithmButtonClicked);
#endif
    connect(btnToggleAlgoExpand, &QPushButton::clicked,
            this, &ControlPanel::onToggleCompactAlgoClicked);
    connect(mazePresetComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ControlPanel::mazePresetChanged);

    connect(btnRun, &QPushButton::clicked, this, &ControlPanel::runRequested);
    connect(btnCompactRun, &QPushButton::clicked, this, &ControlPanel::runRequested);
    connect(btnAnimate, &QPushButton::clicked, this, &ControlPanel::animateRequested);
    connect(btnStep, &QPushButton::clicked, this, &ControlPanel::stepRequested);
    connect(btnPause, &QPushButton::clicked, this, &ControlPanel::pauseRequested);
    connect(btnStop, &QPushButton::clicked, this, &ControlPanel::stopRequested);
    connect(btnReset, &QPushButton::clicked, this, &ControlPanel::resetRequested);
    connect(btnCompactReset, &QPushButton::clicked, this, &ControlPanel::resetRequested);
    connect(btnSaveRoute, &QPushButton::clicked, this, &ControlPanel::saveRouteRequested);

    connect(speedSlider, &QSlider::valueChanged, this, &ControlPanel::onSpeedSliderChanged);
}

AlgorithmType ControlPanel::getSelectedAlgorithm() const
{
    return selectedAlgorithm;
}

int ControlPanel::getAnimationIntervalMs() const
{
    return speedSlider->value();
}

int ControlPanel::getSelectedMazePreset() const
{
    return mazePresetComboBox->currentIndex();
}

void ControlPanel::setPlaybackState(bool isRunning, bool isPaused)
{
    btnRun->setEnabled(!isRunning);
    btnCompactRun->setEnabled(!isRunning);
    btnAnimate->setEnabled(!isRunning || isPaused);
    btnStep->setEnabled(!isRunning || isPaused);
    btnPause->setEnabled(isRunning && !isPaused);
    btnStop->setEnabled(isRunning);
    btnReset->setEnabled(true);
    btnCompactReset->setEnabled(true);
}

void ControlPanel::setCompactMode(bool compact)
{
    compactMode = compact;
    if (!compact)
        algoExpandedInCompact = false;
    updateCompactVisibility();
}

void ControlPanel::updateCompactVisibility()
{
    algoCompactWidget->setVisible(compactMode);
    algoFullWidget->setVisible(!compactMode || algoExpandedInCompact);
    btnToggleAlgoExpand->setText(algoExpandedInCompact ? "Hide" : "Change");

    playbackCompactWidget->setVisible(compactMode);
    playbackFullWidget->setVisible(!compactMode);
}

void ControlPanel::onToggleCompactAlgoClicked()
{
    algoExpandedInCompact = !algoExpandedInCompact;
    updateCompactVisibility();
}

void ControlPanel::onAlgorithmButtonClicked(int id)
{
    selectedAlgorithm = static_cast<AlgorithmType>(id);
    compactAlgoLabel->setText(getAlgorithmName(selectedAlgorithm));
    if (compactMode && algoExpandedInCompact)
    {
        algoExpandedInCompact = false;
        updateCompactVisibility();
    }
    emit algorithmChanged(selectedAlgorithm);
}

void ControlPanel::onSpeedSliderChanged(int value)
{
    speedValueLabel->setText(QString("%1 ms / step").arg(value));
    emit speedChanged(value);
}
