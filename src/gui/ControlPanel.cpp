#include "ControlPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>

ControlPanel::ControlPanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(10);

    // 1. Algorithm Selection Group
    QGroupBox *algoGroup = new QGroupBox("Algorithm", this);
    QVBoxLayout *algoLayout = new QVBoxLayout(algoGroup);
    algoLayout->setContentsMargins(12, 16, 12, 12);

    algoComboBox = new QComboBox(this);
    algoComboBox->addItem("BFS (Breadth-First Search — Min Moves)", static_cast<int>(AlgorithmType::BFS));
    algoComboBox->addItem("Dijkstra (Min Weighted Cost)", static_cast<int>(AlgorithmType::Dijkstra));
    algoComboBox->addItem("DFS (Depth-First Search — Traversal)", static_cast<int>(AlgorithmType::DFS));
    algoLayout->addWidget(algoComboBox);

    mainLayout->addWidget(algoGroup);

    // 2. Maze Selection Group
    QGroupBox *mazeGroup = new QGroupBox("Maze Preset", this);
    QVBoxLayout *mazeLayout = new QVBoxLayout(mazeGroup);
    mazeLayout->setContentsMargins(12, 16, 12, 12);

    mazePresetComboBox = new QComboBox(this);
    mazePresetComboBox->addItem("Sample 7x7 Maze (Coursework Baseline)", 0);
    mazePresetComboBox->addItem("Cost Challenge 7x7 (Difficult vs Hazard)", 1);
    mazePresetComboBox->addItem("Open 8x8 Grid (Multiple Alternate Paths)", 2);
    mazePresetComboBox->addItem("Unsolvable Maze (No Path Demonstration)", 3);
    mazeLayout->addWidget(mazePresetComboBox);

    mainLayout->addWidget(mazeGroup);

    // 3. Execution & Animation Controls
    QGroupBox *controlGroup = new QGroupBox("Playback", this);
    QVBoxLayout *controlVBox = new QVBoxLayout(controlGroup);
    controlVBox->setContentsMargins(12, 16, 12, 12);
    controlVBox->setSpacing(10);

    QGridLayout *btnGrid = new QGridLayout();
    btnGrid->setSpacing(8);

    btnRun = new QPushButton("Run", this);
    btnRun->setProperty("variant", "primary");

    btnAnimate = new QPushButton("Animate", this);
    btnAnimate->setProperty("variant", "accent");

    btnStep = new QPushButton("Step", this);
    btnStep->setProperty("variant", "amber");

    btnPause = new QPushButton("Pause", this);
    btnPause->setEnabled(false);
    btnPause->setProperty("variant", "amber");

    btnStop = new QPushButton("Stop", this);
    btnStop->setEnabled(false);
    btnStop->setProperty("variant", "rose");

    btnReset = new QPushButton("Reset", this);
    btnReset->setProperty("variant", "rose");

    btnGrid->addWidget(btnRun, 0, 0);
    btnGrid->addWidget(btnAnimate, 0, 1);
    btnGrid->addWidget(btnStep, 1, 0);
    btnGrid->addWidget(btnPause, 1, 1);
    btnGrid->addWidget(btnStop, 2, 0);
    btnGrid->addWidget(btnReset, 2, 1);

    controlVBox->addLayout(btnGrid);

    // Speed Slider
    QHBoxLayout *speedHeader = new QHBoxLayout();
    QLabel *speedLabel = new QLabel("Animation Speed", this);
    speedLabel->setProperty("role", "caption");
    speedValueLabel = new QLabel("60 ms / step", this);
    speedValueLabel->setProperty("role", "value");
    speedHeader->addWidget(speedLabel);
    speedHeader->addStretch();
    speedHeader->addWidget(speedValueLabel);
    controlVBox->addLayout(speedHeader);

    speedSlider = new QSlider(Qt::Horizontal, this);
    speedSlider->setRange(10, 300);
    speedSlider->setValue(60);
    speedSlider->setInvertedAppearance(false);
    controlVBox->addWidget(speedSlider);

    mainLayout->addWidget(controlGroup);

    // 4. Route Saving
    QGroupBox *storageGroup = new QGroupBox("Route Storage", this);
    QVBoxLayout *storageLayout = new QVBoxLayout(storageGroup);
    storageLayout->setContentsMargins(12, 16, 12, 12);
    btnSaveRoute = new QPushButton("Save Route to History", this);
    btnSaveRoute->setProperty("variant", "emerald");
    storageLayout->addWidget(btnSaveRoute);
    mainLayout->addWidget(storageGroup);

    mainLayout->addStretch();

    // Signal connections
    connect(algoComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ControlPanel::onAlgorithmIndexChanged);
    connect(mazePresetComboBox, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, &ControlPanel::mazePresetChanged);

    connect(btnRun, &QPushButton::clicked, this, &ControlPanel::runRequested);
    connect(btnAnimate, &QPushButton::clicked, this, &ControlPanel::animateRequested);
    connect(btnStep, &QPushButton::clicked, this, &ControlPanel::stepRequested);
    connect(btnPause, &QPushButton::clicked, this, &ControlPanel::pauseRequested);
    connect(btnStop, &QPushButton::clicked, this, &ControlPanel::stopRequested);
    connect(btnReset, &QPushButton::clicked, this, &ControlPanel::resetRequested);
    connect(btnSaveRoute, &QPushButton::clicked, this, &ControlPanel::saveRouteRequested);

    connect(speedSlider, &QSlider::valueChanged, this, &ControlPanel::onSpeedSliderChanged);
}

AlgorithmType ControlPanel::getSelectedAlgorithm() const
{
    int data = algoComboBox->currentData().toInt();
    return static_cast<AlgorithmType>(data);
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
    btnAnimate->setEnabled(!isRunning || isPaused);
    btnStep->setEnabled(!isRunning || isPaused);
    btnPause->setEnabled(isRunning && !isPaused);
    btnStop->setEnabled(isRunning);
    btnReset->setEnabled(true);
}

void ControlPanel::onAlgorithmIndexChanged(int index)
{
    Q_UNUSED(index);
    emit algorithmChanged(getSelectedAlgorithm());
}

void ControlPanel::onSpeedSliderChanged(int value)
{
    speedValueLabel->setText(QString("%1 ms / step").arg(value));
    emit speedChanged(value);
}
