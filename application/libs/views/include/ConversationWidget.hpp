#ifndef CHATTY_CONVERSATION_WIDGET_HPP
#define CHATTY_CONVERSATION_WIDGET_HPP

#include <QWidget>

#include "RecordingsHandler.hpp"
#include "UtterancesHandler.hpp"

class QLabel;
class QLineEdit;
class QListWidget;
class QProgressBar;
class QPushButton;
class QTableWidget;

namespace chatty::views {

/*!
 * @brief The main screen: recordings on the left, what people said in the selected one on the right, the robot's
 *        voice at the bottom.
 * @details Knows nothing about the models: asks for work with signals and receives results through slots.
 */
class ConversationWidget : public QWidget {
    Q_OBJECT

public:
    explicit ConversationWidget(const data::Database &database, QWidget *parent = nullptr);

    void addRecording(const QString &path);

public slots:
    void showReady();
    void showUtterance(const chatty::Utterance &utterance);
    void showProgress(double position_s, double duration_s);
    void showListened();
    void showError(const QString &error);

signals:
    void listenRequested(const QString &path);
    void stopRequested();
    void speakRequested(const QString &text);

private:
    void chooseRecording();
    void toggleListening();
    void removeRecording();
    void speak();
    void reloadRecordings();
    void reloadUtterances();
    void appendRow(const Utterance &utterance);
    void updateControls();
    void setStatus(const QString &text, const QString &signal_state);
    [[nodiscard]] qint64 selectedId() const;

    data::RecordingsHandler recordings;
    data::UtterancesHandler utterances;
    bool is_ready = false;
    qint64 listening_id = 0;    //!< 0 while nothing is being listened to.

    QListWidget *recordings_list;
    QTableWidget *utterances_table;
    QPushButton *open_button;
    QPushButton *listen_button;
    QPushButton *remove_button;
    QPushButton *speak_button;
    QLineEdit *speak_edit;
    QProgressBar *progress_bar;
    QLabel *status_label;
};

}    // namespace chatty::views

#endif    // CHATTY_CONVERSATION_WIDGET_HPP
