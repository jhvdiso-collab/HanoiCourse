#include "configwidget.h"
#include "widgets.h"

#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QList>
#include <QSignalBlocker>
#include <QStringList>
#include <QSpinBox>

using namespace std;

QString modeName(Rules mode) {
    switch (mode) {
    case Rules::Classic: return QObject::tr("Классический");
    case Rules::Adjacent: return QObject::tr("Соседние ходы");
    case Rules::SmallestRestricted: return QObject::tr("Малое кольцо");
    }
    return {};
}

ConfigWidget::ConfigWidget(QWidget* parent, bool horizontal) : QWidget(parent) {
    mode = new QComboBox;
    mode->setObjectName(horizontal ? "rules" : "configMode");
    for (Rules rules : {Rules::Classic, Rules::Adjacent, Rules::SmallestRestricted}) {
        mode->addItem(modeName(rules), int(rules));
    }
    pegs = new QSpinBox;
    pegs->setObjectName(horizontal ? "pegs" : "configPegs");
    pegs->setRange(3, 6);
    disks = new QSpinBox;
    disks->setObjectName(horizontal ? "disks" : "configDisks");
    disks->setRange(1, 8);
    disks->setValue(8);
    if (horizontal) {
        QHBoxLayout* fields = new QHBoxLayout(this);
        fields->setContentsMargins(0, 0, 0, 0);
        fields->setSpacing(12);
        const QStringList captions{tr("Режим"), tr("Стержни"), tr("Кольца")};
        const QList<QWidget*> controls{mode, pegs, disks};
        for (int i = 0; i < controls.size(); ++i) {
            QVBoxLayout* field = new QVBoxLayout;
            QLabel* caption = makeLabel(captions[i], "muted");
            caption->setBuddy(controls[i]);
            field->addWidget(caption);
            field->addWidget(controls[i]);
            fields->addLayout(field, i == 0 ? 1 : 0);
        }
    } else {
        QFormLayout* form = new QFormLayout(this);
        form->setContentsMargins(0, 0, 0, 0);
        form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
        form->addRow(tr("Режим"), mode);
        form->addRow(tr("Стержни"), pegs);
        form->addRow(tr("Кольца"), disks);
    }
    connect(mode, &QComboBox::currentIndexChanged, this, &ConfigWidget::updatePegAvailability);
    connect(pegs, &QSpinBox::valueChanged, this, &ConfigWidget::updatePegAvailability);
    connect(disks, &QSpinBox::valueChanged, this, &ConfigWidget::changed);
}

void ConfigWidget::updatePegAvailability() {
    const bool classic = config().rules == Rules::Classic;
    if (!classic) {
        const QSignalBlocker blocker(pegs);
        pegs->setValue(3);
    }
    pegs->setEnabled(mode->isEnabled() && classic);
    emit changed();
}

GameConfig ConfigWidget::config() const {
    return {pegs->value(), disks->value(), static_cast<Rules>(mode->currentData().toInt())};
}

void ConfigWidget::reset() {
    const QSignalBlocker modeBlock(mode);
    const QSignalBlocker pegsBlock(pegs);
    const QSignalBlocker disksBlock(disks);
    mode->setCurrentIndex(0);
    pegs->setValue(3);
    pegs->setEnabled(mode->isEnabled());
    disks->setValue(8);
}

void ConfigWidget::setEditable(bool editable) {
    mode->setEnabled(editable);
    disks->setEnabled(editable);
    pegs->setEnabled(editable && config().rules == Rules::Classic);
}
