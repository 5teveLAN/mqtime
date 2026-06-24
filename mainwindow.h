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

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

signals:
    void mqttConfigSubmitted(const QString &host, int port);
    void roleSelected(const QString &username, bool isHost);
    void createEventSubmitted(const QString &eventName, const QStringList &dates, const QTime &startTime, const QTime &endTime);
    void joinEventSubmitted(const QString &inviteCode);
    void timeSelectionChanged(const QStringList &timeSlots);

public slots:
    void onRoleSetupSuccessed(bool isHost);
    void onEventCreationSuccessed(QString inviteCode, Event *event);
    void onEventJoinSuccessed(Event *event);
    void onEventJoinFailed();
    void onEventMatrixUpdated(Event *event);

private slots:
    void on_btnHost_clicked();
    void on_btnGuest_clicked();
    void on_btnCreateEvent_clicked();
    void on_btnJoinEvent_clicked();
    void on_pushButton_clicked();
    void on_btnYourTime_clicked();
    void on_btnGroupTime_clicked();

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
