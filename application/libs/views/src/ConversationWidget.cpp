#include "ConversationWidget.hpp"

#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QProgressBar>
#include <QPushButton>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

#include "ThemeLoader.hpp"

namespace chatty::views {

namespace {

using gui::toolkit::theme::ThemeLoader;

constexpr int ID_ROLE = Qt::UserRole;
constexpr int PATH_ROLE = Qt::UserRole + 1;

QString timeText(const double seconds) {
    const int tenths = qRound(seconds * 10.0);
    return QStringLiteral("%1:%2.%3").arg(tenths / 600).arg(tenths / 10 % 60, 2, 10, QLatin1Char('0')).arg(tenths % 10);
}

}    // namespace

ConversationWidget::ConversationWidget(const data::Database &database, QWidget *const parent)
    : QWidget(parent),
      recordings(database),
      utterances(database),
      recordings_list(new QListWidget),
      utterances_table(new QTableWidget(0, 4)),
      open_button(new QPushButton(tr("Добавить запись…"))),
      listen_button(new QPushButton),
      remove_button(new QPushButton(tr("Удалить"))),
      speak_button(new QPushButton(tr("Сказать"))),
      speak_edit(new QLineEdit),
      progress_bar(new QProgressBar),
      status_label(new QLabel) {
    recordings_list->setObjectName(QStringLiteral("recordings_list"));
    utterances_table->setObjectName(QStringLiteral("utterances_table"));
    listen_button->setObjectName(QStringLiteral("listen_button"));
    remove_button->setObjectName(QStringLiteral("remove_button"));
    speak_button->setObjectName(QStringLiteral("speak_button"));
    speak_edit->setObjectName(QStringLiteral("speak_edit"));
    status_label->setObjectName(QStringLiteral("status_label"));
    ThemeLoader::setStyleTag(listen_button, QStringLiteral("primary"));
    ThemeLoader::setStyleTag(remove_button, QStringLiteral("danger"));

    utterances_table->setHorizontalHeaderLabels({tr("Время"), tr("Язык"), tr("Что сказал человек"), tr("Команды")});
    utterances_table->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    utterances_table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Stretch);
    utterances_table->verticalHeader()->hide();
    utterances_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    utterances_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    utterances_table->setWordWrap(true);
    speak_edit->setPlaceholderText(tr("Фраза робота по-русски или по-английски"));
    progress_bar->setTextVisible(false);
    progress_bar->setRange(0, 1000);

    auto *const recordings_title = new QLabel(tr("Записи"));
    ThemeLoader::setStyleProperty(recordings_title, "kind", QStringLiteral("title"));
    auto *const left = new QWidget;
    auto *const left_layout = new QVBoxLayout(left);
    left_layout->addWidget(recordings_title);
    left_layout->addWidget(recordings_list);
    left_layout->addWidget(open_button);
    left_layout->addWidget(remove_button);

    auto *const controls = new QHBoxLayout;
    controls->addWidget(listen_button);
    controls->addWidget(progress_bar, 1);
    controls->addWidget(status_label);
    auto *const voice = new QHBoxLayout;
    voice->addWidget(speak_edit, 1);
    voice->addWidget(speak_button);
    auto *const right = new QWidget;
    auto *const right_layout = new QVBoxLayout(right);
    right_layout->addLayout(controls);
    right_layout->addWidget(utterances_table, 1);
    right_layout->addLayout(voice);

    auto *const splitter = new QSplitter;
    splitter->addWidget(left);
    splitter->addWidget(right);
    splitter->setStretchFactor(1, 1);
    auto *const layout = new QVBoxLayout(this);
    layout->addWidget(splitter);

    connect(open_button, &QPushButton::clicked, this, &ConversationWidget::chooseRecording);
    connect(listen_button, &QPushButton::clicked, this, &ConversationWidget::toggleListening);
    connect(remove_button, &QPushButton::clicked, this, &ConversationWidget::removeRecording);
    connect(speak_button, &QPushButton::clicked, this, &ConversationWidget::speak);
    connect(speak_edit, &QLineEdit::returnPressed, speak_button, &QPushButton::click);
    connect(speak_edit, &QLineEdit::textChanged, this, &ConversationWidget::updateControls);
    connect(recordings_list, &QListWidget::currentRowChanged, this, &ConversationWidget::reloadUtterances);

    setStatus(tr("Загрузка моделей…"), QStringLiteral("searching"));
    reloadRecordings();
}

void ConversationWidget::addRecording(const QString &path) {
    const auto id = recordings.add(QFileInfo(path).absoluteFilePath());
    if (!id) {
        showError(QString::fromStdString(id.error()));
        return;
    }
    reloadRecordings();
    for (int row = 0; row < recordings_list->count(); ++row) {
        if (recordings_list->item(row)->data(ID_ROLE).toLongLong() == *id) {
            recordings_list->setCurrentRow(row);
        }
    }
}

void ConversationWidget::showReady() {
    is_ready = true;
    setStatus(tr("Готов"), QStringLiteral("locked"));
    updateControls();
}

void ConversationWidget::showUtterance(const Utterance &utterance) {
    if (!utterance.is_finished) {
        return;
    }
    if (const auto added = utterances.add(listening_id, utterance); !added) {
        showError(QString::fromStdString(added.error()));
        return;
    }
    if (selectedId() == listening_id) {
        appendRow(utterance);
        utterances_table->scrollToBottom();
    }
}

void ConversationWidget::showProgress(const double position_s, const double duration_s) {
    progress_bar->setValue(qRound(progress_bar->maximum() * position_s / duration_s));
    setStatus(tr("Слушаю %1 из %2").arg(timeText(position_s), timeText(duration_s)), QStringLiteral("searching"));
}

void ConversationWidget::showListened() {
    listening_id = 0;
    progress_bar->setValue(0);
    setStatus(tr("Готов"), QStringLiteral("locked"));
    updateControls();
}

void ConversationWidget::showError(const QString &error) {
    listening_id = 0;
    progress_bar->setValue(0);
    setStatus(error, QStringLiteral("lost"));
    updateControls();
}

void ConversationWidget::chooseRecording() {
    const QString path = QFileDialog::getOpenFileName(
            this, tr("Запись с платы робота, 6 каналов, 16 кГц"), {}, tr("Звук (*.flac *.wav)"));
    if (!path.isEmpty()) {
        addRecording(path);
    }
}

void ConversationWidget::toggleListening() {
    if (listening_id != 0) {
        emit stopRequested();
        return;
    }
    if (const auto cleared = utterances.clear(selectedId()); !cleared) {
        showError(QString::fromStdString(cleared.error()));
        return;
    }
    listening_id = selectedId();
    reloadUtterances();
    emit listenRequested(recordings_list->currentItem()->data(PATH_ROLE).toString());
}

void ConversationWidget::removeRecording() {
    if (const auto removed = recordings.remove(selectedId()); !removed) {
        showError(QString::fromStdString(removed.error()));
        return;
    }
    reloadRecordings();
}

void ConversationWidget::speak() {
    emit speakRequested(speak_edit->text().trimmed());
}

void ConversationWidget::reloadRecordings() {
    const auto list = recordings.list();
    if (!list) {
        showError(QString::fromStdString(list.error()));
        return;
    }
    recordings_list->clear();
    for (const auto &[id, path] : *list) {
        auto *const item = new QListWidgetItem(QFileInfo(path).fileName(), recordings_list);
        item->setData(ID_ROLE, id);
        item->setData(PATH_ROLE, path);
        item->setToolTip(path);
    }
    recordings_list->setCurrentRow(0);
    reloadUtterances();
}

void ConversationWidget::reloadUtterances() {
    utterances_table->setRowCount(0);
    updateControls();
    const auto list = utterances.list(selectedId());
    if (!list) {
        showError(QString::fromStdString(list.error()));
        return;
    }
    for (const Utterance &utterance : *list) {
        appendRow(utterance);
    }
}

void ConversationWidget::appendRow(const Utterance &utterance) {
    QStringList keywords;
    for (const std::string &keyword : utterance.keywords) {
        keywords.append(QString::fromStdString(keyword));
    }
    const std::string_view language = languageCode(utterance.language);
    const QStringList cells {
            timeText(utterance.start_s),
            QString::fromLatin1(language.data(), static_cast<qsizetype>(language.size())),
            QString::fromStdString(utterance.text),
            keywords.join(QStringLiteral(", ")),
    };
    const int row = utterances_table->rowCount();
    utterances_table->insertRow(row);
    for (int column = 0; column < cells.size(); ++column) {
        utterances_table->setItem(row, column, new QTableWidgetItem(cells[column]));
    }
}

void ConversationWidget::updateControls() {
    const bool is_listening = listening_id != 0;
    listen_button->setText(is_listening ? tr("Остановить") : tr("Слушать"));
    listen_button->setEnabled(is_ready && (is_listening || selectedId() != 0));
    remove_button->setEnabled(!is_listening && selectedId() != 0);
    speak_button->setEnabled(is_ready && !is_listening && !speak_edit->text().trimmed().isEmpty());
}

void ConversationWidget::setStatus(const QString &text, const QString &signal_state) {
    status_label->setText(text);
    ThemeLoader::setSignalState(status_label, signal_state);
}

qint64 ConversationWidget::selectedId() const {
    const auto *const item = recordings_list->currentItem();
    return item == nullptr ? 0 : item->data(ID_ROLE).toLongLong();
}

}    // namespace chatty::views
