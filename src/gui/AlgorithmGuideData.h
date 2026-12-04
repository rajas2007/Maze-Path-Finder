#ifndef ALGORITHM_GUIDE_DATA_H
#define ALGORITHM_GUIDE_DATA_H

#include "MazeTypes.h"

#include <QString>
#include <QVector>

struct AlgoGuide
{
    AlgorithmType type;
    QString shortLabel;
    QString name;
    QString tagline;
    QString dataStructure;
    QString optimal;
    QString timeComplexity;
    QString spaceComplexity;
    QString howItWorks;
    QString onThisMaze;
    QString imagePath;
    QString imageCaption;
    QString pseudocode;
};

const QVector<AlgoGuide> &algorithmGuides();
int guideIndexForAlgorithm(AlgorithmType algo);

#endif // ALGORITHM_GUIDE_DATA_H
