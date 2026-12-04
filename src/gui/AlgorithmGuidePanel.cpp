#include "AlgorithmGuidePanel.h"
#include "AlgorithmGuideData.h"

#include <QButtonGroup>
#include <QEvent>
#include <QFont>
#include <QFontMetrics>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeySequence>
#include <QLabel>
#include <QPixmap>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QShortcut>
#include <QSizePolicy>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QVariant>
#include <QWheelEvent>

namespace {
constexpr int kMinZoomPercent = 70;
constexpr int kMaxZoomPercent = 180;
constexpr int kZoomStepPercent = 10;
constexpr int kDefaultZoomPercent = 100;
} // namespace

AlgorithmGuidePanel::AlgorithmGuidePanel(QWidget *parent)
    : QWidget(parent)
    , m_zoomPercent(kDefaultZoomPercent)
{
    setupUi();
    setupZoomShortcuts();
    applyZoom();
    showPage(0);
}

int AlgorithmGuidePanel::currentPageIndex() const
{
    return stackedPages->currentIndex();
}

int AlgorithmGuidePanel::zoomPercent() const
{
    return m_zoomPercent;
}

void AlgorithmGuidePanel::showPage(int index)
{
    const int pageCount = stackedPages->count();
    if (pageCount == 0)
        return;

    int clamped = index;
    if (clamped < 0)
        clamped = 0;
    else if (clamped >= pageCount)
        clamped = pageCount - 1;

    stackedPages->setCurrentIndex(clamped);

    if (QAbstractButton *btn = algoButtonGroup->button(clamped))
        btn->setChecked(true);

    lblPageIndicator->setText(QStringLiteral("Page %1 / %2").arg(clamped + 1).arg(pageCount));
    btnPrev->setEnabled(clamped > 0);
    btnNext->setEnabled(clamped < pageCount - 1);
}

void AlgorithmGuidePanel::showAlgorithm(AlgorithmType algo)
{
    showPage(guideIndexForAlgorithm(algo));
}

void AlgorithmGuidePanel::zoomIn()
{
    setZoomPercent(m_zoomPercent + kZoomStepPercent);
}

void AlgorithmGuidePanel::zoomOut()
{
    setZoomPercent(m_zoomPercent - kZoomStepPercent);
}

void AlgorithmGuidePanel::resetZoom()
{
    setZoomPercent(kDefaultZoomPercent);
}

void AlgorithmGuidePanel::setZoomPercent(int percent)
{
    const int clamped = qBound(kMinZoomPercent, percent, kMaxZoomPercent);
    if (clamped == m_zoomPercent)
        return;

    m_zoomPercent = clamped;
    applyZoom();
}

bool AlgorithmGuidePanel::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Wheel)
    {
        auto *wheelEvent = static_cast<QWheelEvent *>(event);
        if (wheelEvent->modifiers() & Qt::ControlModifier)
        {
            const int deltaY = wheelEvent->angleDelta().y();
            if (deltaY > 0)
                zoomIn();
            else if (deltaY < 0)
                zoomOut();
            wheelEvent->accept();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void AlgorithmGuidePanel::setupZoomShortcuts()
{
    auto addShortcut = [this](const QKeySequence &seq, void (AlgorithmGuidePanel::*slot)()) {
        auto *sc = new QShortcut(seq, this);
        sc->setContext(Qt::WindowShortcut);
        connect(sc, &QShortcut::activated, this, [this, slot]() {
            if (isVisible())
                (this->*slot)();
        });
    };

    // Distinct non-overlapping shortcuts for Ctrl++, Ctrl+=, Ctrl+-, Ctrl+_, Ctrl+0
    addShortcut(QKeySequence(QStringLiteral("Ctrl++")), &AlgorithmGuidePanel::zoomIn);
    addShortcut(QKeySequence(QStringLiteral("Ctrl+=")), &AlgorithmGuidePanel::zoomIn);
    addShortcut(QKeySequence(QStringLiteral("Ctrl+-")), &AlgorithmGuidePanel::zoomOut);
    addShortcut(QKeySequence(QStringLiteral("Ctrl+_")), &AlgorithmGuidePanel::zoomOut);
    addShortcut(QKeySequence(QStringLiteral("Ctrl+0")), &AlgorithmGuidePanel::resetZoom);

    installEventFilter(this);
}

void AlgorithmGuidePanel::applyZoom()
{
    const double scale = static_cast<double>(m_zoomPercent) / 100.0;
    auto px = [scale](int basePx, int minPx = 10) -> int {
        return qMax(minPx, qRound(basePx * scale));
    };

    sidebarFrame->setFixedWidth(qBound(210, qRound(255 * scale), 430));

    const int pagePadH = px(24, 14);
    const int pagePadV = px(22, 12);
    const int pageSpace = px(18, 10);
    for (QVBoxLayout *layout : pageLayouts)
    {
        layout->setContentsMargins(pagePadH, pagePadV, pagePadH, pagePadV);
        layout->setSpacing(pageSpace);
    }

    const int badgeSpace = px(10, 6);
    for (QHBoxLayout *row : badgeRows)
    {
        row->setSpacing(badgeSpace);
    }

    const int secPadH = px(18, 10);
    const int secPadV = px(16, 10);
    const int secSpace = px(8, 5);
    for (QVBoxLayout *layout : sectionLayouts)
    {
        layout->setContentsMargins(secPadH, secPadV, secPadH, secPadV);
        layout->setSpacing(secSpace);
    }

    const int pseudoFontPx = px(15, 11);
    QFont monoFont(QStringLiteral("Consolas"));
    monoFont.setStyleHint(QFont::Monospace);
    monoFont.setWeight(QFont::DemiBold);
    monoFont.setPixelSize(pseudoFontPx);
    const int lineHeight = QFontMetrics(monoFont).lineSpacing();

    for (int i = 0; i < pseudoEdits.size(); ++i)
    {
        pseudoEdits[i]->setFont(monoFont);
        const int idealHeight = qBound(px(180, 140),
                                       pseudoLineCounts[i] * lineHeight + px(30, 20),
                                       px(540, 320));
        pseudoEdits[i]->setMinimumHeight(idealHeight);
    }

    const int maxImgW = qBound(400, px(640), 960);
    const int maxImgH = qBound(210, px(310), 480);
    for (int i = 0; i < imageLabels.size(); ++i)
    {
        if (!originalPixmaps[i].isNull())
        {
            imageLabels[i]->setPixmap(
                originalPixmaps[i].scaled(maxImgW, maxImgH, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    }

    // Dynamic size-only QSS rules cascade cleanly over theme.qss colors and borders
    setStyleSheet(QStringLiteral(
        "QLabel#guideSidebarTitle { font-size: %1px; font-weight: 700; }\n"
        "QLabel#guideNotationText { font-size: %2px; font-weight: 600; }\n"
        "QPushButton#guideNavItem { font-size: %3px; font-weight: 600; padding: %4px %5px; }\n"
        "QLabel#guideTitle { font-size: %6px; font-weight: 700; }\n"
        "QLabel#guideTagline { font-size: %7px; font-weight: 600; }\n"
        "QLabel#guideBadge { font-size: %8px; font-weight: 600; padding: %9px %10px; }\n"
        "QLabel#guideSectionLabel { font-size: %11px; font-weight: 700; }\n"
        "QLabel#guideBody { font-size: %12px; font-weight: 600; }\n"
        "QLabel#guideImageCaption { font-size: %13px; font-weight: 600; }\n"
        "QPushButton#guidePseudoToggle { font-size: %14px; font-weight: 700; padding: %15px %16px; }\n"
        "QPlainTextEdit#guidePseudo { font-size: %17px; font-weight: 600; padding: %18px %19px; }\n"
        "QPushButton#guidePageNavBtn { font-size: %20px; font-weight: 700; padding: %21px %22px; min-width: %23px; }\n"
        "QLabel#guidePageLabel { font-size: %24px; font-weight: 700; }\n")
        .arg(px(13))
        .arg(px(13))
        .arg(px(14))
        .arg(px(10, 6))
        .arg(px(14, 8))
        .arg(px(28, 18))
        .arg(px(16, 12))
        .arg(px(14, 11))
        .arg(px(10, 6))
        .arg(px(14, 8))
        .arg(px(13, 10))
        .arg(px(16, 12))
        .arg(px(14, 11))
        .arg(px(14, 11))
        .arg(px(9, 6))
        .arg(px(18, 12))
        .arg(pseudoFontPx)
        .arg(px(12, 8))
        .arg(px(14, 10))
        .arg(px(14, 11))
        .arg(px(8, 5))
        .arg(px(20, 12))
        .arg(px(115, 90))
        .arg(px(14, 11)));

    btnZoomReset->setText(QStringLiteral("%1%").arg(m_zoomPercent));
    btnZoomOut->setEnabled(m_zoomPercent > kMinZoomPercent);
    btnZoomIn->setEnabled(m_zoomPercent < kMaxZoomPercent);
}

void AlgorithmGuidePanel::setupUi()
{
    auto *rootLayout = new QVBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(10);

    auto *bodyLayout = new QHBoxLayout();
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(12);

    // --- Left vertical selector sidebar ---
    sidebarFrame = new QFrame(this);
    sidebarFrame->setObjectName(QStringLiteral("guideSidebar"));
    sidebarFrame->setFixedWidth(255);
    auto *sidebarLayout = new QVBoxLayout(sidebarFrame);
    sidebarLayout->setContentsMargins(14, 14, 14, 14);
    sidebarLayout->setSpacing(8);

    auto *sidebarTitle = new QLabel(QStringLiteral("ALGORITHMS"), sidebarFrame);
    sidebarTitle->setObjectName(QStringLiteral("guideSidebarTitle"));
    sidebarLayout->addWidget(sidebarTitle);

    auto *sidebarScroll = new QScrollArea(sidebarFrame);
    sidebarScroll->setObjectName(QStringLiteral("guideSidebarScroll"));
    sidebarScroll->setWidgetResizable(true);
    sidebarScroll->setFrameShape(QFrame::NoFrame);
    sidebarScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    auto *sidebarList = new QWidget(sidebarScroll);
    sidebarList->setObjectName(QStringLiteral("guideSidebarList"));
    sidebarList->setAttribute(Qt::WA_StyledBackground, true);
    auto *btnListLayout = new QVBoxLayout(sidebarList);
    btnListLayout->setContentsMargins(0, 0, 0, 0);
    btnListLayout->setSpacing(6);

    algoButtonGroup = new QButtonGroup(this);
    algoButtonGroup->setExclusive(true);

    const auto &guides = algorithmGuides();
    for (int i = 0; i < guides.size(); ++i)
    {
        auto *btn = new QPushButton(QStringLiteral("%1. %2").arg(i + 1).arg(guides[i].shortLabel),
                                    sidebarList);
        btn->setCheckable(true);
        btn->setProperty("role", QStringLiteral("algoOption"));
        btn->setObjectName(QStringLiteral("guideNavItem"));
        btn->setCursor(Qt::PointingHandCursor);
        btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        algoButtonGroup->addButton(btn, i);
        btnListLayout->addWidget(btn);
    }
    btnListLayout->addStretch(1);

    sidebarScroll->setWidget(sidebarList);
    sidebarScroll->installEventFilter(this);
    sidebarScroll->viewport()->installEventFilter(this);
    sidebarLayout->addWidget(sidebarScroll, 1);

    auto *notationCard = new QFrame(sidebarFrame);
    notationCard->setObjectName(QStringLiteral("guideNotationBox"));
    auto *notationLayout = new QVBoxLayout(notationCard);
    notationLayout->setContentsMargins(12, 10, 12, 10);
    notationLayout->setSpacing(4);

    auto *notationTitle = new QLabel(QStringLiteral("NOTATION"), notationCard);
    notationTitle->setObjectName(QStringLiteral("guideSectionLabel"));
    auto *notationText = new QLabel(
        QStringLiteral("V = walkable cells\nE = edges (at most 4V)\nd = shortest path moves"),
        notationCard);
    notationText->setObjectName(QStringLiteral("guideNotationText"));
    notationText->setWordWrap(true);

    notationLayout->addWidget(notationTitle);
    notationLayout->addWidget(notationText);
    sidebarLayout->addWidget(notationCard);

    bodyLayout->addWidget(sidebarFrame);

    // --- Right stacked pages area ---
    stackedPages = new QStackedWidget(this);
    stackedPages->setObjectName(QStringLiteral("guideStack"));
    for (int i = 0; i < guides.size(); ++i)
    {
        stackedPages->addWidget(createGuidePage(i));
    }
    bodyLayout->addWidget(stackedPages, 1);

    rootLayout->addLayout(bodyLayout, 1);

    // --- Bottom Previous / Page X / 8 / Zoom / Next bar ---
    auto *navBar = new QFrame(this);
    navBar->setObjectName(QStringLiteral("guideNavBar"));
    auto *navLayout = new QHBoxLayout(navBar);
    navLayout->setContentsMargins(14, 8, 14, 8);
    navLayout->setSpacing(10);

    btnPrev = new QPushButton(QStringLiteral("< Previous"), navBar);
    btnPrev->setObjectName(QStringLiteral("guidePageNavBtn"));
    btnPrev->setCursor(Qt::PointingHandCursor);

    lblPageIndicator = new QLabel(QStringLiteral("Page 1 / %1").arg(guides.size()), navBar);
    lblPageIndicator->setObjectName(QStringLiteral("guidePageLabel"));
    lblPageIndicator->setAlignment(Qt::AlignCenter);

    auto *zoomHint = new QLabel(QStringLiteral("Text Size:"), navBar);
    zoomHint->setObjectName(QStringLiteral("guideZoomLabel"));

    btnZoomOut = new QPushButton(QStringLiteral("-"), navBar);
    btnZoomOut->setObjectName(QStringLiteral("guideZoomBtn"));
    btnZoomOut->setToolTip(QStringLiteral("Decrease text size (Ctrl + - or Ctrl + Scroll Down)"));
    btnZoomOut->setCursor(Qt::PointingHandCursor);

    btnZoomReset = new QPushButton(QStringLiteral("100%"), navBar);
    btnZoomReset->setObjectName(QStringLiteral("guideZoomBtn"));
    btnZoomReset->setToolTip(QStringLiteral("Reset text size to 100% (Ctrl + 0)"));
    btnZoomReset->setCursor(Qt::PointingHandCursor);

    btnZoomIn = new QPushButton(QStringLiteral("+"), navBar);
    btnZoomIn->setObjectName(QStringLiteral("guideZoomBtn"));
    btnZoomIn->setToolTip(QStringLiteral("Increase text size (Ctrl + + / Ctrl + = or Ctrl + Scroll Up)"));
    btnZoomIn->setCursor(Qt::PointingHandCursor);

    btnNext = new QPushButton(QStringLiteral("Next >"), navBar);
    btnNext->setObjectName(QStringLiteral("guidePageNavBtn"));
    btnNext->setCursor(Qt::PointingHandCursor);

    navLayout->addWidget(btnPrev);
    navLayout->addStretch(1);
    navLayout->addWidget(lblPageIndicator);
    navLayout->addStretch(1);
    navLayout->addWidget(zoomHint);
    navLayout->addWidget(btnZoomOut);
    navLayout->addWidget(btnZoomReset);
    navLayout->addWidget(btnZoomIn);
    navLayout->addSpacing(8);
    navLayout->addWidget(btnNext);

    rootLayout->addWidget(navBar);

#if QT_VERSION >= QT_VERSION_CHECK(5, 15, 0)
    connect(algoButtonGroup, &QButtonGroup::idClicked, this, &AlgorithmGuidePanel::showPage);
#else
    connect(algoButtonGroup, QOverload<int>::of(&QButtonGroup::buttonClicked),
            this, &AlgorithmGuidePanel::showPage);
#endif

    connect(btnPrev, &QPushButton::clicked, this, [this]() {
        showPage(stackedPages->currentIndex() - 1);
    });
    connect(btnNext, &QPushButton::clicked, this, [this]() {
        showPage(stackedPages->currentIndex() + 1);
    });
    connect(btnZoomOut, &QPushButton::clicked, this, &AlgorithmGuidePanel::zoomOut);
    connect(btnZoomReset, &QPushButton::clicked, this, &AlgorithmGuidePanel::resetZoom);
    connect(btnZoomIn, &QPushButton::clicked, this, &AlgorithmGuidePanel::zoomIn);
}

QWidget *AlgorithmGuidePanel::createGuidePage(int index)
{
    const AlgoGuide &guide = algorithmGuides().at(index);

    auto *scrollArea = new QScrollArea(this);
    scrollArea->setObjectName(QStringLiteral("guideScroll"));
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->installEventFilter(this);
    scrollArea->viewport()->installEventFilter(this);

    auto *pageWidget = new QWidget(scrollArea);
    pageWidget->setObjectName(QStringLiteral("guidePageContainer"));
    pageWidget->setAttribute(Qt::WA_StyledBackground, true);
    pageWidget->installEventFilter(this);

    auto *pageLayout = new QVBoxLayout(pageWidget);
    pageLayout->setContentsMargins(24, 22, 24, 24);
    pageLayout->setSpacing(18);
    pageLayouts.append(pageLayout);

    // 1. Title & Tagline
    auto *headerBox = new QVBoxLayout();
    headerBox->setSpacing(6);

    auto *lblTitle = new QLabel(guide.name, pageWidget);
    lblTitle->setObjectName(QStringLiteral("guideTitle"));
    lblTitle->setWordWrap(true);
    lblTitle->setTextInteractionFlags(Qt::TextSelectableByMouse);

    auto *lblTagline = new QLabel(guide.tagline, pageWidget);
    lblTagline->setObjectName(QStringLiteral("guideTagline"));
    lblTagline->setWordWrap(true);
    lblTagline->setTextInteractionFlags(Qt::TextSelectableByMouse);

    headerBox->addWidget(lblTitle);
    headerBox->addWidget(lblTagline);
    pageLayout->addLayout(headerBox);

    // 2. Badge labels row (4 equal-width cards spanning the page width cleanly)
    auto *badgeRow = new QHBoxLayout();
    badgeRow->setSpacing(10);
    badgeRows.append(badgeRow);

    const QStringList badgeTexts = {
        QStringLiteral("<b>Data Structure</b><br/>") + guide.dataStructure.toHtmlEscaped(),
        QStringLiteral("<b>Optimal?</b><br/>") + guide.optimal.toHtmlEscaped(),
        QStringLiteral("<b>Time Complexity</b><br/>") + guide.timeComplexity.toHtmlEscaped(),
        QStringLiteral("<b>Space Complexity</b><br/>") + guide.spaceComplexity.toHtmlEscaped()
    };

    for (const QString &text : badgeTexts)
    {
        auto *badge = new QLabel(text, pageWidget);
        badge->setObjectName(QStringLiteral("guideBadge"));
        badge->setWordWrap(true);
        badge->setTextFormat(Qt::RichText);
        badge->setAlignment(Qt::AlignLeft | Qt::AlignTop);
        badge->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        badgeRow->addWidget(badge, 1);
    }
    pageLayout->addLayout(badgeRow);

    // 3 & 4. Side-by-side "How it works" + "On this maze"
    auto *infoRow = new QHBoxLayout();
    infoRow->setSpacing(12);

    auto *howCard = new QFrame(pageWidget);
    howCard->setObjectName(QStringLiteral("guideSection"));
    auto *howLayout = new QVBoxLayout(howCard);
    howLayout->setContentsMargins(18, 16, 18, 16);
    howLayout->setSpacing(8);
    sectionLayouts.append(howLayout);

    auto *howHeader = new QLabel(QStringLiteral("HOW IT WORKS"), howCard);
    howHeader->setObjectName(QStringLiteral("guideSectionLabel"));

    auto *howBody = new QLabel(guide.howItWorks, howCard);
    howBody->setObjectName(QStringLiteral("guideBody"));
    howBody->setWordWrap(true);
    howBody->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    howBody->setTextInteractionFlags(Qt::TextSelectableByMouse);

    howLayout->addWidget(howHeader);
    howLayout->addWidget(howBody, 1);

    auto *mazeCard = new QFrame(pageWidget);
    mazeCard->setObjectName(QStringLiteral("guideSection"));
    auto *mazeLayout = new QVBoxLayout(mazeCard);
    mazeLayout->setContentsMargins(18, 16, 18, 16);
    mazeLayout->setSpacing(8);
    sectionLayouts.append(mazeLayout);

    auto *mazeHeader = new QLabel(QStringLiteral("ON THIS MAZE"), mazeCard);
    mazeHeader->setObjectName(QStringLiteral("guideSectionLabel"));

    auto *mazeBody = new QLabel(guide.onThisMaze, mazeCard);
    mazeBody->setObjectName(QStringLiteral("guideBody"));
    mazeBody->setWordWrap(true);
    mazeBody->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    mazeBody->setTextInteractionFlags(Qt::TextSelectableByMouse);

    mazeLayout->addWidget(mazeHeader);
    mazeLayout->addWidget(mazeBody, 1);

    infoRow->addWidget(howCard, 3);
    infoRow->addWidget(mazeCard, 2);
    pageLayout->addLayout(infoRow);

    // 5. Visual Diagram + Short Image Description
    auto *visualCard = new QFrame(pageWidget);
    visualCard->setObjectName(QStringLiteral("guideSection"));
    auto *visualLayout = new QVBoxLayout(visualCard);
    visualLayout->setContentsMargins(18, 16, 18, 16);
    visualLayout->setSpacing(10);
    sectionLayouts.append(visualLayout);

    auto *visualHeader = new QLabel(QStringLiteral("VISUAL DIAGRAM"), visualCard);
    visualHeader->setObjectName(QStringLiteral("guideSectionLabel"));
    visualLayout->addWidget(visualHeader);

    auto *frameCenterRow = new QHBoxLayout();
    frameCenterRow->addStretch(1);

    auto *visualFrame = new QFrame(visualCard);
    visualFrame->setObjectName(QStringLiteral("guideVisualFrame"));
    auto *visualFrameLayout = new QVBoxLayout(visualFrame);
    visualFrameLayout->setContentsMargins(10, 10, 10, 10);

    auto *lblImage = new QLabel(visualFrame);
    lblImage->setAlignment(Qt::AlignCenter);
    QPixmap pix(guide.imagePath);
    originalPixmaps.append(pix);
    imageLabels.append(lblImage);
    if (!pix.isNull())
    {
        lblImage->setPixmap(pix.scaled(640, 310, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    visualFrameLayout->addWidget(lblImage);
    frameCenterRow->addWidget(visualFrame);
    frameCenterRow->addStretch(1);
    visualLayout->addLayout(frameCenterRow);

    auto *lblCaption = new QLabel(guide.imageCaption, visualCard);
    lblCaption->setObjectName(QStringLiteral("guideImageCaption"));
    lblCaption->setWordWrap(true);
    lblCaption->setAlignment(Qt::AlignCenter);
    lblCaption->setTextInteractionFlags(Qt::TextSelectableByMouse);
    visualLayout->addWidget(lblCaption);

    pageLayout->addWidget(visualCard);

    // 6. Show/Hide Pseudocode toggle + QPlainTextEdit
    auto *pseudoToggleRow = new QHBoxLayout();
    auto *btnPseudoToggle = new QPushButton(QStringLiteral("Show Pseudocode"), pageWidget);
    btnPseudoToggle->setObjectName(QStringLiteral("guidePseudoToggle"));
    btnPseudoToggle->setCheckable(true);
    btnPseudoToggle->setChecked(false);
    btnPseudoToggle->setCursor(Qt::PointingHandCursor);
    pseudoToggleRow->addWidget(btnPseudoToggle);
    pseudoToggleRow->addStretch(1);
    pageLayout->addLayout(pseudoToggleRow);

    auto *pseudoEdit = new QPlainTextEdit(guide.pseudocode, pageWidget);
    pseudoEdit->setObjectName(QStringLiteral("guidePseudo"));
    pseudoEdit->setReadOnly(true);
    pseudoEdit->setVisible(false);
    pseudoEdit->setLineWrapMode(QPlainTextEdit::NoWrap);
    pseudoEdit->installEventFilter(this);
    pseudoEdit->viewport()->installEventFilter(this);

    const int lineCount = guide.pseudocode.count(QLatin1Char('\n')) + 2;
    pseudoEdits.append(pseudoEdit);
    pseudoLineCounts.append(lineCount);

    pageLayout->addWidget(pseudoEdit);

    connect(btnPseudoToggle, &QPushButton::toggled, this,
            [btnPseudoToggle, pseudoEdit](bool checked) {
        pseudoEdit->setVisible(checked);
        btnPseudoToggle->setText(checked ? QStringLiteral("Hide Pseudocode")
                                         : QStringLiteral("Show Pseudocode"));
    });

    pageLayout->addStretch(1);
    scrollArea->setWidget(pageWidget);
    return scrollArea;
}
