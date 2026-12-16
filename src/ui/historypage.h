#pragma once

#include "storage.h"

#include <QWidget>
#include <string>

class QComboBox;
class QLabel;
class QPushButton;
class QTableWidget;

class HistoryPage : public QWidget {
public:
    explicit HistoryPage(QWidget* parent = nullptr);
    void setUser(const std::string& login);
    void refresh();

private:
    void clearFilters();
    void resetFilters();
    void addRecord();
    void editSelectedRecord();
    void viewReport();
    void viewHistory();
    void updateActions();
    bool selectedRecord(GameRecord& record);
    void editRecord(bool adding);
    void removeRecord();
    void createReport();

    std::string player;
    bool viewingReport = false;
    QWidget* filterControls;
    QComboBox* mode;
    QComboBox* pegs;
    QComboBox* disks;
    QComboBox* sort;
    QComboBox* direction;
    QLabel* source;
    QLabel* status;
    QTableWidget* table;
    QPushButton* add;
    QPushButton* edit;
    QPushButton* remove;
    QPushButton* create;
    QPushButton* reset;
    QPushButton* history;
};
