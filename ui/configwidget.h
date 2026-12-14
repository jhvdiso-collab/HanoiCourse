#pragma once

#include "hanoi.h"

#include <QWidget>

class QComboBox;
class QSpinBox;

QString modeName(Rules mode);

class ConfigWidget : public QWidget {
    Q_OBJECT

public:
    explicit ConfigWidget(QWidget* parent = nullptr, bool horizontal = false);
    GameConfig config() const;
    void reset();
    void setEditable(bool editable);

signals:
    void changed();

private:
    void updatePegAvailability();

    QComboBox* mode;
    QSpinBox* pegs;
    QSpinBox* disks;
};
