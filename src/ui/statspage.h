#pragma once

#include <QWidget>
#include <string>

class ConfigWidget;
class QLabel;

class StatsPage : public QWidget {
public:
    explicit StatsPage(QWidget* parent = nullptr);
    void setUser(const std::string& login);
    void refresh();

private:
    ConfigWidget* settings;
    QLabel* summary;
    std::string player;
};
