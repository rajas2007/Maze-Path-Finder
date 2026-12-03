#ifndef CONTROL_PANEL_H
#define CONTROL_PANEL_H

#include <QWidget>
#include <QComboBox>
#include <QPushButton>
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
    void onAlgorithmIndexChanged(int index);
    void onSpeedSliderChanged(int value);

private:
    QComboBox *algoComboBox;
    QComboBox *mazePresetComboBox;

    QPushButton *btnRun;
    QPushButton *btnAnimate;
    QPushButton *btnStep;
    QPushButton *btnPause;
    QPushButton *btnStop;
    QPushButton *btnReset;
    QPushButton *btnSaveRoute;

    QSlider *speedSlider;
    QLabel *speedValueLabel;
};

#endif // CONTROL_PANEL_H
