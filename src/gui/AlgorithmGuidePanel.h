#ifndef ALGORITHM_GUIDE_PANEL_H
#define ALGORITHM_GUIDE_PANEL_H

#include "MazeTypes.h"

#include <QList>
#include <QPixmap>
#include <QWidget>

class QButtonGroup;
class QEvent;
class QFrame;
class QHBoxLayout;
class QLabel;
class QPlainTextEdit;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;

class AlgorithmGuidePanel : public QWidget
{
    Q_OBJECT

public:
    explicit AlgorithmGuidePanel(QWidget *parent = nullptr);

    int currentPageIndex() const;
    int zoomPercent() const;

public slots:
    void showPage(int index);
    void showAlgorithm(AlgorithmType algo);
    void zoomIn();
    void zoomOut();
    void resetZoom();
    void setZoomPercent(int percent);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setupUi();
    void setupZoomShortcuts();
    void applyZoom();
    QWidget *createGuidePage(int index);

    QFrame *sidebarFrame;
    QButtonGroup *algoButtonGroup;
    QStackedWidget *stackedPages;
    QPushButton *btnPrev;
    QPushButton *btnNext;
    QPushButton *btnZoomOut;
    QPushButton *btnZoomReset;
    QPushButton *btnZoomIn;
    QLabel *lblPageIndicator;

    QList<QVBoxLayout *> pageLayouts;
    QList<QHBoxLayout *> badgeRows;
    QList<QVBoxLayout *> sectionLayouts;
    QList<QPlainTextEdit *> pseudoEdits;
    QList<int> pseudoLineCounts;
    QList<QLabel *> imageLabels;
    QList<QPixmap> originalPixmaps;

    int m_zoomPercent;
};

#endif // ALGORITHM_GUIDE_PANEL_H
