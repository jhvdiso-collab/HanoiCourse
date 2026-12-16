#include "statspage.h"
#include "widgets.h"
#include "configwidget.h"
#include "binary_io.h"
#include "solver.h"
#include "storage.h"

#include <QLabel>
#include <QVBoxLayout>

using namespace std;

StatsPage::StatsPage(QWidget* parent) : QWidget(parent) {
    setObjectName("stats");
    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(26, 22, 26, 22);
    page->setSpacing(14);
    page->addWidget(makeLabel(tr("Статистика"), "pageTitle"));

    QVBoxLayout* panelLayout = addPanel(page, 16, 14, 14);
    panelLayout->addWidget(makeLabel(tr("Игровая конфигурация"), "sectionTitle"));
    settings = new ConfigWidget;
    panelLayout->addWidget(settings);

    QVBoxLayout* resultsLayout = addPanel(page, 16, 14, 14);
    resultsLayout->addWidget(makeLabel(tr("Результаты"), "sectionTitle"));
    summary = makeLabel({}, "statsSummary");
    summary->setWordWrap(true);
    summary->setTextFormat(Qt::PlainText);
    resultsLayout->addWidget(summary);
    page->addStretch();
    connect(settings, &ConfigWidget::changed, this, &StatsPage::refresh);
}

void StatsPage::setUser(const string& login) {
    player = login;
    settings->reset();
    summary->clear();
}

void StatsPage::refresh() {
    if (player.empty()) return;
    GameConfig config = settings->config();
    try {
        int minimum = minimumMoves(config);
        GameStats stats{};
        try {
            stats = getStats(player, config);
        } catch (const MissingBinaryFile&) {
            // Отсутствие файла означает, что ещё ни одна партия не сохранена.
        }
        QString best = stats.count == 0 ? tr("—") : QString::number(stats.best);
        summary->setText(tr("Количество партий — %1\nЛучший результат — %2\nМинимум BFS — %3")
                             .arg(stats.count).arg(best).arg(minimum));
    } catch (const exception& error) {
        summary->setText(QString::fromUtf8(error.what()));
    }
}
