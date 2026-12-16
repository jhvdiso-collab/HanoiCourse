#include "historypage.h"
#include "widgets.h"
#include "configwidget.h"
#include "binary_io.h"
#include "solver.h"

#include <QComboBox>
#include <QDateTime>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFrame>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <charconv>

using namespace std;

static QString recordDate(const GameRecord& record, bool withSeconds = true) {
    return QDateTime::fromSecsSinceEpoch(record.timestamp).toLocalTime()
        .toString(withSeconds ? "dd.MM.yyyy HH:mm:ss" : "dd.MM.yyyy HH:mm");
}

static QString recordDetails(const GameRecord& record) {
    return QObject::tr("%1\n%2, стержней — %3, колец — %4\nХодов — %5, минимум — %6")
        .arg(recordDate(record), modeName(static_cast<Rules>(record.rules)))
        .arg(record.pegs).arg(record.disks).arg(record.moves).arg(record.minimum);
}

static QDialogButtonBox* dialogButtons(const QString& action) {
    QDialogButtonBox* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QPushButton* confirm = buttons->button(QDialogButtonBox::Ok);
    QPushButton* cancel = buttons->button(QDialogButtonBox::Cancel);
    confirm->setObjectName("confirmRecord");
    confirm->setText(action);
    cancel->setText(QObject::tr("Отмена"));
    confirm->setIcon(QIcon());
    cancel->setIcon(QIcon());
    return buttons;
}

static QVBoxLayout* createDialogLayout(QDialog& dialog) {
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(18, 16, 18, 16);
    layout->addWidget(makeLabel(dialog.windowTitle(), "dialogTitle"));
    return layout;
}

namespace {

class RecordDialog : public QDialog {
public:
    RecordDialog(QWidget* parent, const string& player, const GameRecord& record, bool adding);

private:
    void showError(const QString& message);
    void updateMinimum();
    void saveRecord();

    const string& player;
    uint64_t recordId;
    int minimum;
    ConfigWidget* settings = nullptr;
    QLabel* minimumLabel = nullptr;
    QLineEdit* moves;
    QLabel* errorLabel;
    QPushButton* confirm;
};

RecordDialog::RecordDialog(QWidget* parent, const string& player, const GameRecord& record, bool adding)
    : QDialog(parent), player(player), recordId(record.id), minimum(record.minimum) {
    setWindowTitle(adding ? HistoryPage::tr("Добавить результат") : HistoryPage::tr("Изменить число ходов"));
    QVBoxLayout* layout = createDialogLayout(*this);
    if (adding) {
        settings = new ConfigWidget;
        layout->addWidget(settings);
        minimumLabel = new QLabel;
        layout->addWidget(minimumLabel);
    } else {
        QLabel* details = makeLabel(recordDetails(record), "recordDetails");
        details->setWordWrap(true);
        layout->addWidget(details);
    }
    moves = new QLineEdit;
    moves->setObjectName("recordMoves");
    if (!adding) moves->setText(QString::number(record.moves));
    QLabel* caption = new QLabel(HistoryPage::tr("Фактическое число ходов"));
    caption->setBuddy(moves);
    layout->addWidget(caption);
    layout->addWidget(moves);
    errorLabel = makeLabel({}, "dialogError");
    errorLabel->setWordWrap(true);
    errorLabel->setTextFormat(Qt::PlainText);
    layout->addWidget(errorLabel);
    QDialogButtonBox* buttons = dialogButtons(adding ? HistoryPage::tr("Добавить")
                                                    : HistoryPage::tr("Подтвердить изменение"));
    confirm = buttons->button(QDialogButtonBox::Ok);
    layout->addWidget(buttons);
    if (settings) {
        connect(settings, &ConfigWidget::changed, this, &RecordDialog::updateMinimum);
        updateMinimum();
    }
    connect(buttons, &QDialogButtonBox::accepted, this, &RecordDialog::saveRecord);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    moves->setFocus();
}

void RecordDialog::showError(const QString& message) {
    errorLabel->setText(message);
    adjustSize();
}

void RecordDialog::updateMinimum() {
    minimum = 0;
    try {
        minimum = minimumMoves(settings->config());
        minimumLabel->setText(HistoryPage::tr("Минимум BFS — %1").arg(minimum));
        errorLabel->clear();
    } catch (const exception& error) {
        minimumLabel->clear();
        showError(QString::fromUtf8(error.what()));
    }
    confirm->setEnabled(minimum > 0);
}

void RecordDialog::saveRecord() {
    const string input = moves->text().trimmed().toStdString();
    uint64_t value = 0;
    const char* end = input.data() + input.size();
    const from_chars_result parsed = from_chars(input.data(), end, value);
    if (parsed.ptr != end || parsed.ec == errc::invalid_argument) {
        showError(HistoryPage::tr("Введите целое число ходов цифрами."));
        return;
    }
    if (parsed.ec == errc::result_out_of_range) {
        showError(HistoryPage::tr("Число ходов слишком большое."));
        return;
    }
    if (value < static_cast<uint64_t>(minimum)) {
        showError(HistoryPage::tr("Число ходов должно быть не менее %1.").arg(minimum));
        return;
    }
    try {
        if (settings) {
            addGame(player, settings->config(), value, minimum);
        } else if (!editMoves(player, recordId, value)) {
            showError(HistoryPage::tr("Выбранная партия больше недоступна."));
            return;
        }
        accept();
    } catch (const exception& error) {
        showError(QString::fromUtf8(error.what()));
    }
}

}

HistoryPage::HistoryPage(QWidget* parent) : QWidget(parent) {
    setObjectName("history");
    QVBoxLayout* page = new QVBoxLayout(this);
    page->setContentsMargins(16, 18, 16, 16);
    page->setSpacing(12);
    page->addWidget(makeLabel(tr("История партий"), "pageTitle"));

    QFrame* filters = new QFrame;
    filters->setObjectName("panel");
    QGridLayout* fields = new QGridLayout(filters);
    fields->setContentsMargins(12, 10, 12, 10);
    filterControls = new QWidget;
    filterControls->setObjectName("historyFilters");
    QGridLayout* filterFields = new QGridLayout(filterControls);
    filterFields->setContentsMargins(0, 0, 0, 0);
    fields->addWidget(filterControls, 0, 0, 1, 3);
    mode = new QComboBox;
    mode->setObjectName("filterMode");
    mode->addItem(tr("Все режимы"), 0);
    for (Rules rules : {Rules::Classic, Rules::Adjacent, Rules::SmallestRestricted}) {
        mode->addItem(modeName(rules), int(rules));
    }
    pegs = new QComboBox;
    pegs->setObjectName("filterPegs");
    pegs->addItem(tr("Любое"), 0);
    for (int n = 3; n <= 6; ++n) pegs->addItem(QString::number(n), n);
    disks = new QComboBox;
    disks->setObjectName("filterDisks");
    disks->addItem(tr("Любое"), 0);
    for (int n = 1; n <= 8; ++n) disks->addItem(QString::number(n), n);
    sort = new QComboBox;
    sort->setObjectName("historySort");
    sort->addItem(tr("Дата и время"), 3);
    sort->addItem(tr("Ходы"), 2);
    sort->addItem(tr("Порядок записи"), 1);
    sort->setToolTip(tr("Порядок записи соответствует внутреннему номеру партии."));
    direction = new QComboBox;
    direction->setObjectName("historyDirection");
    direction->addItems({tr("По возрастанию"), tr("По убыванию")});
    direction->setCurrentIndex(1);
    const QList<QComboBox*> combos{mode, pegs, disks, sort, direction};
    const QStringList captions{tr("Режим"), tr("Стержни"), tr("Кольца"), tr("Сортировка"), tr("Направление")};
    for (int i = 0; i < combos.size(); ++i) {
        QLabel* caption = new QLabel(captions[i]);
        caption->setBuddy(combos[i]);
        QGridLayout* group = i < 3 ? filterFields : fields;
        int row = i < 3 ? 0 : 1;
        group->addWidget(caption, row, i % 3);
        group->addWidget(combos[i], row + 1, i % 3);
        connect(combos[i], &QComboBox::currentIndexChanged, this, &HistoryPage::refresh);
    }
    reset = makeButton(tr("Сбросить"), "resetFilters");
    reset->setToolTip(tr("Сбросить фильтры"));
    fields->addWidget(reset, 2, 2);
    connect(reset, &QPushButton::clicked, this, &HistoryPage::resetFilters);
    page->addWidget(filters);

    QVBoxLayout* resultsLayout = addPanel(page, 12, 10, 10, 1);
    source = makeLabel({}, "sectionTitle");
    resultsLayout->addWidget(source);
    table = new QTableWidget(0, 7);
    table->setObjectName("historyTable");
    table->setHorizontalHeaderLabels({tr("№"), tr("Дата и время"), tr("Режим"), tr("Стержни"),
                                      tr("Кольца"), tr("Ходы"), tr("Минимум")});
    table->verticalHeader()->hide();
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);

    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
    resultsLayout->addWidget(table, 1);
    status = makeLabel({}, "historyStatus");
    status->setWordWrap(true);
    status->setTextFormat(Qt::PlainText);
    resultsLayout->addWidget(status);

    QHBoxLayout* actions = new QHBoxLayout;
    add = makeButton(tr("Добавить"), "addRecord");
    edit = makeButton(tr("Изменить ходы"), "editRecord");
    remove = makeButton(tr("Удалить"), "deleteRecord");
    actions->addWidget(add);
    actions->addWidget(edit);
    actions->addWidget(remove);
    actions->addStretch();
    page->addLayout(actions);
    QGridLayout* reports = new QGridLayout;
    create = makeButton(tr("Сформировать выборку"), "createReport");
    QPushButton* view = makeButton(tr("Открыть выборку"), "viewReport");
    history = makeButton(tr("Открыть историю"), "viewHistory");
    reports->addWidget(create, 0, 0);
    reports->addWidget(view, 0, 1);
    reports->addWidget(history, 1, 0);
    reports->setColumnStretch(2, 1);
    page->addLayout(reports);

    connect(table, &QTableWidget::itemSelectionChanged, this, &HistoryPage::updateActions);
    connect(add, &QPushButton::clicked, this, &HistoryPage::addRecord);
    connect(edit, &QPushButton::clicked, this, &HistoryPage::editSelectedRecord);
    connect(remove, &QPushButton::clicked, this, &HistoryPage::removeRecord);
    connect(create, &QPushButton::clicked, this, &HistoryPage::createReport);
    connect(view, &QPushButton::clicked, this, &HistoryPage::viewReport);
    connect(history, &QPushButton::clicked, this, &HistoryPage::viewHistory);
    setUser({});
}

void HistoryPage::clearFilters() {
    const QSignalBlocker blockMode(mode), blockPegs(pegs), blockDisks(disks);
    mode->setCurrentIndex(0);
    pegs->setCurrentIndex(0);
    disks->setCurrentIndex(0);
}

void HistoryPage::resetFilters() {
    clearFilters();
    refresh();
}

void HistoryPage::viewReport() {
    viewingReport = true;
    refresh();
}

void HistoryPage::viewHistory() {
    viewingReport = false;
    refresh();
}

void HistoryPage::setUser(const string& login) {
    player = login;
    viewingReport = false;
    clearFilters();
    const QSignalBlocker blockSort(sort), blockDirection(direction);
    sort->setCurrentIndex(0);
    direction->setCurrentIndex(1);
    table->setRowCount(0);
    source->clear();
    status->clear();
    updateActions();
}

void HistoryPage::refresh() {
    table->setRowCount(0);
    if (player.empty()) {
        updateActions();
        return;
    }
    const QString file = viewingReport ? "report.bin" : "games.bin";
    source->setText(viewingReport ? tr("Сохранённая выборка") : tr("Мои партии"));
    try {
        GameList games = loadGames(player, viewingReport);
        sortGames(games.records, sort->currentData().toInt(), direction->currentIndex() == 1);
        uint32_t filterMode = 0;
        uint32_t filterPegs = 0;
        uint32_t filterDisks = 0;
        if (!viewingReport) {
            filterMode = mode->currentData().toUInt();
            filterPegs = pegs->currentData().toUInt();
            filterDisks = disks->currentData().toUInt();
        }
        for (const GameRecord& record : games.records) {
            if ((filterMode && record.rules != filterMode) ||
                (filterPegs && record.pegs != filterPegs) ||
                (filterDisks && record.disks != filterDisks)) continue;
            const int row = table->rowCount();
            table->insertRow(row);
            const QStringList values{QString::number(row + 1), recordDate(record, false),
                modeName(static_cast<Rules>(record.rules)), QString::number(record.pegs),
                QString::number(record.disks), QString::number(record.moves), QString::number(record.minimum)};
            for (int col = 0; col < values.size(); ++col) {
                QTableWidgetItem* item = new QTableWidgetItem(values[col]);
                if (col == 1) item->setToolTip(recordDate(record));
                if (col == 0) item->setData(Qt::UserRole, QVariant::fromValue<qulonglong>(record.id));
                if (col == 0 || col >= 3) item->setTextAlignment(Qt::AlignCenter);
                table->setItem(row, col, item);
            }
        }
        if (games.emptyFile) {
            status->setText(tr("Файл %1 пуст.").arg(file));
        } else if (games.records.empty()) {
            status->setText(tr("Нет партий текущего игрока."));
        } else if (table->rowCount() == 0) {
            status->setText(tr("Нет партий по выбранным фильтрам."));
        } else {
            status->setText(tr("Партий в таблице — %1").arg(table->rowCount()));
        }
    } catch (const MissingBinaryFile& error) {
        status->setText(QString::fromUtf8(error.what()));
    } catch (const exception& error) {
        status->setText(tr("Не удалось прочитать %1. %2").arg(file, QString::fromUtf8(error.what())));
    }
    updateActions();
}

void HistoryPage::updateActions() {
    const bool canEdit = !player.empty() && !viewingReport;
    const bool selected = !table->selectedItems().isEmpty();
    add->setEnabled(canEdit);
    edit->setEnabled(canEdit && selected);
    remove->setEnabled(canEdit && selected);
    create->setEnabled(!player.empty());
    filterControls->setEnabled(canEdit);
    filterControls->setVisible(!viewingReport);
    reset->setEnabled(canEdit);
    reset->setVisible(!viewingReport);
    history->setVisible(viewingReport);
}

bool HistoryPage::selectedRecord(GameRecord& record) {
    if (player.empty() || viewingReport) return false;
    const QModelIndexList rows = table->selectionModel()->selectedRows();
    if (rows.isEmpty()) return false;
    const QTableWidgetItem* item = table->item(rows.first().row(), 0);
    if (!item) return false;
    try {
        if (findGame(player, item->data(Qt::UserRole).toULongLong(), record)) return true;
        status->setText(tr("Выбранная партия больше недоступна."));
    } catch (const exception& error) {
        status->setText(QString::fromUtf8(error.what()));
    }
    return false;
}

void HistoryPage::addRecord() {
    editRecord(true);
}

void HistoryPage::editSelectedRecord() {
    editRecord(false);
}

void HistoryPage::editRecord(bool adding) {
    if (player.empty() || viewingReport) return;
    GameRecord record{};
    if (!adding && !selectedRecord(record)) return;

    RecordDialog dialog(this, player, record, adding);
    if (dialog.exec() == QDialog::Accepted) {
        refresh();
        status->setText((adding ? tr("Запись добавлена.") : tr("Запись обновлена.")) +
                        " " + status->text());
    } else {
        status->setText(tr("Операция отменена."));
    }
}

void HistoryPage::removeRecord() {
    GameRecord record{};
    if (!selectedRecord(record)) return;
    QMessageBox dialog(QMessageBox::Question, tr("Удаление партии"), tr("Удалить выбранную партию?"),
                       QMessageBox::Yes | QMessageBox::No, this);
    dialog.setInformativeText(recordDetails(record));
    dialog.button(QMessageBox::Yes)->setText(tr("Удалить"));
    dialog.button(QMessageBox::No)->setText(tr("Отмена"));
    dialog.setDefaultButton(QMessageBox::No);
    if (dialog.exec() != QMessageBox::Yes) {
        status->setText(tr("Операция отменена."));
        return;
    }
    try {
        if (deleteGame(player, record.id)) {
            refresh();
            status->setText(tr("Запись удалена.") + " " + status->text());
        } else {
            status->setText(tr("Выбранная партия больше недоступна."));
        }
    } catch (const exception& error) {
        status->setText(QString::fromUtf8(error.what()));
    }
}

void HistoryPage::createReport() {
    if (player.empty()) return;
    QDialog dialog(this);
    dialog.setWindowTitle(tr("Сформировать выборку"));
    QVBoxLayout* layout = createDialogLayout(dialog);
    QLabel* instructions = new QLabel(tr("Выберите конфигурацию партий для report.bin."));
    instructions->setWordWrap(true);
    layout->addWidget(instructions);
    ConfigWidget* settings = new ConfigWidget;
    layout->addWidget(settings);
    QDialogButtonBox* buttons = dialogButtons(tr("Сформировать"));
    layout->addWidget(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    try {
        size_t count = exportGames(player, settings->config());
        if (viewingReport) {
            refresh();
        } else {
            status->setText(tr("Записей в report.bin — %1. Для просмотра откройте выборку.").arg(count));
        }
    } catch (const exception& error) {
        status->setText(QString::fromUtf8(error.what()));
    }
}
