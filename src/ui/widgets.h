#pragma once

#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

inline QLabel* makeLabel(const QString& text, const char* name) {
    QLabel* label = new QLabel(text);
    label->setObjectName(name);
    return label;
}

inline QPushButton* makeButton(const QString& text, const char* name) {
    QPushButton* button = new QPushButton(text);
    button->setObjectName(name);
    return button;
}

inline QVBoxLayout* addPanel(QVBoxLayout* page, int horizontal, int top, int bottom, int stretch = 0) {
    QFrame* panel = new QFrame;
    panel->setObjectName("panel");
    QVBoxLayout* layout = new QVBoxLayout(panel);
    layout->setContentsMargins(horizontal, top, horizontal, bottom);
    page->addWidget(panel, stretch);
    return layout;
}
