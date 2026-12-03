#ifndef CONTROL_PANEL_H
#define CONTROL_PANEL_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
#include <QButtonGroup>
#include <QSlider>
#include <QLabel>
#include "MazeTypes.h"

class ControlPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ControlPanel(QWidget *parent = nullptr);

    AlgorithmType getSelectedAlgorithm() const;
    int getAnimationIntervalMs() const;
    int getSelectedMazePreset() const;

    void setPlaybackState(bool isRunning, bool isPaused);
    void setCompactMode(bool compact);

signals:
    void runRequested();
    void animateRequested();
    void stepRequested();
    void pauseRequested();
    void stopRequested();
    void resetRequested();
    void speedChanged(int intervalMs);
    void algorithmChanged(AlgorithmType algo);
    void mazePresetChanged(int presetIndex);
    void saveRouteRequested();

private slots:
    void onAlgorithmButtonClicked(int id);
    void onSpeedSliderChanged(int value);
    void onToggleCompactAlgoClicked();

private:
    QButtonGroup *algoButtonGroup;
    AlgorithmType selectedAlgorithm;
    bool compactMode;
    bool algoExpandedInCompact;

    QWidget *algoFullWidget;
    QWidget *algoCompactWidget;
    QLabel *compactAlgoLabel;
    QPushButton *btnToggleAlgoExpand;

    QComboBox *mazePresetComboBox;

    QWidget *playbackFullWidget;
    QWidget *playbackCompactWidget;
    QPushButton *btnRun;
    QPushButton *btnAnimate;
    QPushButton *btnStep;
    QPushButton *btnPause;
    QPushButton *btnStop;
    QPushButton *btnReset;
    QPushButton *btnCompactRun;
    QPushButton *btnCompactReset;
    QPushButton *btnSaveRoute;

    QSlider *speedSlider;
    QLabel *speedValueLabel;

    void updateCompactVisibility();
};

#endif // CONTROL_PANEL_H
