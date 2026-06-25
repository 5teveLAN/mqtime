#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QStringList>
#include <QTime>
#include "event.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
    Ui::MainWindow *ui;
    Event *m_event;

    void initializeTimeTables();
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    // Setting Page
    void mqttConfigSubmitted(const QString &host, int port);
    // Page 1
    void roleSelected(const QString &username, bool isHost);
    // Page 2 (Host)
    void createEventSubmitted(const QString &eventName, const QStringList &dates, const QTime &startTime, const QTime &endTime);
    // Page 2 (Guest)
    void joinEventSubmitted(const QString &inviteCode);
    // Page 3
    void timeSelectionChanged(const QStringList &timeSlots);
    // MQTT Notification


public slots:
    // Page 1
    void onRoleSetupSuccessed(bool isHost);
    // Page 2 (Host)
    void onEventCreationSuccessed(QString inviteCode, Event *event);
    // Page 2 (Guest)
    void onEventJoinSuccessed(Event *event);
    void onEventJoinFailed();
    // Page 3
    void onEventMatrixUpdated();
    void onVoteUpdated();
    void onEventCompleted();

private slots:
    void on_btnHost_clicked();
    void on_btnGuest_clicked();
    void on_btnCreateEvent_clicked();
    void on_btnJoinEvent_clicked();
    void on_btnSubmitTime_clicked();

    void on_btnGroupTime_clicked();
    void on_btnYourTime_clicked();
};
#endif // MAINWINDOW_H
