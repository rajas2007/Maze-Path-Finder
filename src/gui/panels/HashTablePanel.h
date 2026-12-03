#ifndef HASH_TABLE_PANEL_H
#define HASH_TABLE_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include "RouteHash.h"

class HashTablePanel : public QWidget
{
    Q_OBJECT

public:
    explicit HashTablePanel(QWidget *parent = nullptr);

    void updateHashTable(const RouteHash &hashTable);

private slots:
    void onSearchClicked();

private:
    RouteHash currentHash;

    QLabel *capacityLabel;
    QTableWidget *slotsTable;
    QLineEdit *searchLineEdit;
    QPushButton *btnSearch;
    QLabel *searchResultLabel;

    void populateTable();
};

#endif // HASH_TABLE_PANEL_H
