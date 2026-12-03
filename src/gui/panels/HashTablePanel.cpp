#include "HashTablePanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QGroupBox>
#include <QStyle>

HashTablePanel::HashTablePanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    // Header
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *titleLabel = new QLabel("Hash Table (Fixed 10 Slots, Linear Probing)", this);
    titleLabel->setProperty("role", "panelTitle");
    capacityLabel = new QLabel("Occupancy: 0 / 10 slots (0%)", this);
    capacityLabel->setObjectName("capacityLabel");
    capacityLabel->setProperty("full", false);
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(capacityLabel);
    mainLayout->addLayout(headerLayout);

    // Interactive Search Row
    QHBoxLayout *searchRow = new QHBoxLayout();
    searchRow->setSpacing(10);
    QLabel *prompt = new QLabel("Search Route ID:", this);
    prompt->setProperty("role", "caption");
    searchLineEdit = new QLineEdit(this);
    searchLineEdit->setPlaceholderText("e.g. 1, 2, 12...");
    searchLineEdit->setFixedWidth(120);

    btnSearch = new QPushButton("Search", this);
    btnSearch->setProperty("variant", "primary");

    searchResultLabel = new QLabel("Enter a route ID and click Search to trace linear probing.", this);
    searchResultLabel->setProperty("role", "dim");

    searchRow->addWidget(prompt);
    searchRow->addWidget(searchLineEdit);
    searchRow->addWidget(btnSearch);
    searchRow->addSpacing(12);
    searchRow->addWidget(searchResultLabel);
    searchRow->addStretch();
    mainLayout->addLayout(searchRow);

    // Table of 10 Slots
    QGroupBox *tableGroup = new QGroupBox("Hash Slots (Key % 10)", this);
    QVBoxLayout *tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(12, 16, 12, 12);

    slotsTable = new QTableWidget(this);
    slotsTable->setColumnCount(7);
    slotsTable->setHorizontalHeaderLabels({"Slot Index", "State", "Route ID", "Algorithm", "Cost", "Key % 10", "Collision Status"});
    slotsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    slotsTable->verticalHeader()->setVisible(false);
    slotsTable->verticalHeader()->setDefaultSectionSize(28);
    slotsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    slotsTable->setAlternatingRowColors(true);
    slotsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    tableLayout->addWidget(slotsTable);

    mainLayout->addWidget(tableGroup);

    connect(btnSearch, &QPushButton::clicked, this, &HashTablePanel::onSearchClicked);
    connect(searchLineEdit, &QLineEdit::returnPressed, this, &HashTablePanel::onSearchClicked);
}

void HashTablePanel::updateHashTable(const RouteHash &hashTable)
{
    currentHash = hashTable;
    populateTable();
}

void HashTablePanel::populateTable()
{
    std::vector<HashEntry> tableSlots = currentHash.getSlots();
    int capacity = currentHash.getCapacity();
    int occupied = currentHash.getOccupiedCount();

    int pct = (capacity > 0) ? (occupied * 100 / capacity) : 0;
    QString capStr = QString("Occupancy: %1 / %2 slots (%3%)").arg(occupied).arg(capacity).arg(pct);
    if (occupied == capacity)
        capStr += " — [TABLE FULL]";
    capacityLabel->setText(capStr);
    capacityLabel->setProperty("full", occupied == capacity);
    if (capacityLabel->style())
    {
        capacityLabel->style()->unpolish(capacityLabel);
        capacityLabel->style()->polish(capacityLabel);
    }

    slotsTable->setRowCount(static_cast<int>(tableSlots.size()));

    for (size_t i = 0; i < tableSlots.size(); ++i)
    {
        const auto &entry = tableSlots[i];
        slotsTable->setItem(i, 0, new QTableWidgetItem(QString("[%1]").arg(i)));

        if (entry.occupied)
        {
            int expectedSlot = entry.routeId % 10;
            bool isCollided = (expectedSlot != static_cast<int>(i));

            QTableWidgetItem *stateItem = new QTableWidgetItem("Occupied");
            stateItem->setForeground(QColor(134, 239, 172)); // soft green
            slotsTable->setItem(i, 1, stateItem);

            slotsTable->setItem(i, 2, new QTableWidgetItem(QString("#%1").arg(entry.routeId)));
            slotsTable->setItem(i, 3, new QTableWidgetItem(QString::fromStdString(entry.algorithm)));
            slotsTable->setItem(i, 4, new QTableWidgetItem(QString::number(entry.cost)));
            slotsTable->setItem(i, 5, new QTableWidgetItem(QString::number(expectedSlot)));

            QString collText = isCollided
                ? QString("Collision Probed (Expected Slot %1)").arg(expectedSlot)
                : "Direct Hash Match";
            QTableWidgetItem *collItem = new QTableWidgetItem(collText);
            if (isCollided)
                collItem->setForeground(QColor(254, 215, 170)); // soft amber
            else
                collItem->setForeground(QColor(147, 197, 253)); // soft blue
            slotsTable->setItem(i, 6, collItem);
        }
        else
        {
            QTableWidgetItem *emptyItem = new QTableWidgetItem("Empty");
            emptyItem->setForeground(QColor(113, 113, 122)); // muted gray
            slotsTable->setItem(i, 1, emptyItem);
            slotsTable->setItem(i, 2, new QTableWidgetItem("-"));
            slotsTable->setItem(i, 3, new QTableWidgetItem("-"));
            slotsTable->setItem(i, 4, new QTableWidgetItem("-"));
            slotsTable->setItem(i, 5, new QTableWidgetItem("-"));
            slotsTable->setItem(i, 6, new QTableWidgetItem("Available"));
        }
    }
}

void HashTablePanel::onSearchClicked()
{
    QString text = searchLineEdit->text().trimmed();
    if (text.isEmpty())
    {
        searchResultLabel->setText("<span style='color: #fca5a5;'>Please enter a valid numeric Route ID.</span>");
        return;
    }

    bool ok = false;
    int id = text.toInt(&ok);
    if (!ok)
    {
        searchResultLabel->setText("<span style='color: #fca5a5;'>Invalid input. Route ID must be an integer.</span>");
        return;
    }

    HashLookupResult res = currentHash.find(id);
    if (res.found)
    {
        searchResultLabel->setText(QString(
            "<span style='color: #86efac; font-weight: 600;'>Route Found</span> — "
            "Route ID: <b>#%1</b> | Algorithm: <b>%2</b> | Cost: <b>%3</b> | Slot: <b>[%4]</b> (Probes: <b>%5</b>)")
            .arg(res.routeId).arg(QString::fromStdString(res.algorithm)).arg(res.cost).arg(res.slotIndex).arg(res.probes));

        slotsTable->selectRow(res.slotIndex);
    }
    else
    {
        searchResultLabel->setText(QString(
            "<span style='color: #fca5a5; font-weight: 600;'>Route #%1 Not Found</span> — Checked %2 probe(s) in hash table.")
            .arg(id).arg(res.probes));
        slotsTable->clearSelection();
    }
}
