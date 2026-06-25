#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_btnHost_clicked()
{
    QString username = ui->txtUsername->text().trimmed();
    if (username.isEmpty()) return;
    emit roleSelected(username, true);
}

void MainWindow::on_btnGuest_clicked()
{
    QString username = ui->txtUsername->text().trimmed();
    if (username.isEmpty()) return;
    emit roleSelected(username, false);
}

void MainWindow::onRoleSetupSuccessed(bool isHost)
{
    if (isHost) {
        ui->stackedWidget->setCurrentWidget(ui->page_2_host);
    } else {
        ui->stackedWidget->setCurrentWidget(ui->page_2_guest);
    }
}

void MainWindow::on_btnCreateEvent_clicked()
{
    QString eventName = ui->txtEventName->text().trimmed();
    QStringList dates;

    // 1. Cast the UI widget to your custom MultiSelectCalendar type
    MultiSelectCalendar *multiCalendar = qobject_cast<MultiSelectCalendar*>(ui->calendarWidget);

    if (multiCalendar) {
        // 2. Get the set of selected dates
        QSet<QDate> selectedDates = multiCalendar->getSelectedDates();

        // 3. Convert each QDate to a QString and append to the list
        for (const QDate &date : selectedDates) {
            dates << date.toString("yyyy-MM-dd");
        }
    } else {
        // Fallback safeguard: if casting fails, use the default single selection
        dates << ui->calendarWidget->selectedDate().toString("yyyy-MM-dd");
    }

    auto parseTime = [](const QString &text) -> QTime {
        QTime t = QTime::fromString(text, "h:mm AP");
        if (!t.isValid())
            t = QTime::fromString(text, "hh:mm AP");
        return t;
    };

    QTime startTime = parseTime(ui->comboStartHour->currentText());
    QTime endTime   = parseTime(ui->comboEndHour->currentText());

    emit createEventSubmitted(eventName, dates, startTime, endTime);
}

void MainWindow::initializeTimeTables()
{
    if (!m_event)
    {
        qWarning() << "[MainWindow] m_event is null. Cannot initialize table dimensions.";
        return;
    }

    // 1. Retrieve configurations from the class member object
    QList<QDate> dates = m_event->getSelectedDates();
    QTime startTime = m_event->getStartTime();
    QTime endTime = m_event->getEndTime();

    // 2. Generate Header Text String Streams
    QStringList columnHeaders;
    for (const QDate &date : std::as_const(dates))
    {
        columnHeaders.append(date.toString("yyyy-MM-dd"));
    }

    QStringList rowHeaders;
    QTime currentSlotTime = startTime;
    while (currentSlotTime < endTime)
    {
        rowHeaders.append(currentSlotTime.toString("HH:mm"));
        currentSlotTime = currentSlotTime.addSecs(3600); // 1-hour increments
    }

    // 3. Clear existing contents before re-configuring (Clears text but keeps headers)
    ui->tableYourTime->clearContents();
    ui->tableGroupTime->clearContents();

    // 4. Configure Your Time Table Layout (Page Index 0)
    ui->tableYourTime->setColumnCount(columnHeaders.size());
    ui->tableYourTime->setRowCount(rowHeaders.size());
    ui->tableYourTime->setHorizontalHeaderLabels(columnHeaders);
    ui->tableYourTime->setVerticalHeaderLabels(rowHeaders);
    ui->tableYourTime->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableYourTime->horizontalHeader()->setMinimumSectionSize(100);
    ui->tableYourTime->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableYourTime->verticalHeader()->setMinimumSectionSize(40);

    // Make the entire table non-editable by user double-clicks or keypresses
    ui->tableYourTime->setEditTriggers(QAbstractItemView::NoEditTriggers);
    // Enables cumulative click toggles without needing Ctrl/Cmd
    ui->tableYourTime->setSelectionMode(QAbstractItemView::MultiSelection);
    // 5. Configure Group Time Table Layout (Page Index 1)
    ui->tableGroupTime->setColumnCount(columnHeaders.size());
    ui->tableGroupTime->setRowCount(rowHeaders.size());
    ui->tableGroupTime->setHorizontalHeaderLabels(columnHeaders);
    ui->tableGroupTime->setVerticalHeaderLabels(rowHeaders);
    ui->tableGroupTime->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableGroupTime->horizontalHeader()->setMinimumSectionSize(100);
    ui->tableGroupTime->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    ui->tableGroupTime->verticalHeader()->setMinimumSectionSize(40);

    // Make the group table non-editable as well
    ui->tableGroupTime->setEditTriggers(QAbstractItemView::NoEditTriggers);

    // Disables the dotted selection border around the cell completely
    ui->tableGroupTime->setSelectionMode(QAbstractItemView::NoSelection);
    ui->tableGroupTime->setStyleSheet(
        "QTableWidget::item:hover {"
        "background-color: rgb(255, 255, 255);"
        "}"
        );
    // 6. Initialize Empty Cell Items to Prevent Null Pointer Segment Faults Later
    for (int row = 0; row < rowHeaders.size(); ++row)
    {
        for (int col = 0; col < columnHeaders.size(); ++col)
        {
            // Interactive blank cells for personal input configurations
            QTableWidgetItem *yourItem = new QTableWidgetItem("");
            ui->tableYourTime->setItem(row, col, yourItem);

            // Informative placeholder cells for collective data visualization
            QTableWidgetItem *groupItem = new QTableWidgetItem("");
            groupItem->setTextAlignment(Qt::AlignCenter);

            // Set flags to enabled but NOT selectable
            groupItem->setFlags(Qt::ItemIsEnabled);

            ui->tableGroupTime->setItem(row, col, groupItem);
        }
    }
}

void MainWindow::onEventCreationSuccessed(QString inviteCode, Event *event)
{
    // Save the passed object address directly into the class member pointer
    m_event = event;

    ui->lblInviteCode->setText("Hi👋, 邀請碼: " + inviteCode);
    ui->lblInviteCode_2->setText("Hi👋, 邀請碼: " + inviteCode);

    // Construct the table dimension parameters
    initializeTimeTables();

    // Navigate container stack structures smoothly
    ui->stackedTableContainer->setCurrentIndex(0); // Display personal time grid first
    ui->stackedWidget->setCurrentWidget(ui->page_3);  // Shift main screen layout view
}

void MainWindow::onEventJoinSuccessed(Event *event)
{
    // Save the passed object address directly into the class member pointer
    m_event = event;

    // Construct the table dimension parameters
    initializeTimeTables();

    // Navigate container stack structures smoothly
    ui->stackedTableContainer->setCurrentIndex(0); // Display personal time grid first
    ui->stackedWidget->setCurrentWidget(ui->page_3);  // Shift main screen layout view
}


void MainWindow::on_btnJoinEvent_clicked()
{
    QString inviteCode = ui->txtInviteCode->text().trimmed();
    if (inviteCode.isEmpty()) return;
    emit joinEventSubmitted(inviteCode);
}


void MainWindow::onEventJoinFailed()
{
    QMessageBox::warning(this, "錯誤", "邀請碼無效，請重新輸入！");
}

void MainWindow::on_btnSubmitTime_clicked()
{
    if (!m_event)
    {
        qWarning() << "[MainWindow] m_event is null. Cannot collect time selections.";
        return;
    }

    QList<QTableWidgetItem*> selectedItems = ui->tableYourTime->selectedItems();
    QStringList timeslots;

    // 1. Gather up all selected items sequentially
    for (QTableWidgetItem *item : selectedItems)
    {
        int row = item->row();
        int col = item->column();

        // 2. Reconstruct the string format matching the backend model key structure
        QString datePart = ui->tableYourTime->horizontalHeaderItem(col)->text(); // "yyyy-MM-dd"
        QString timePart = ui->tableYourTime->verticalHeaderItem(row)->text();   // "HH:mm"
        QString slotString = QString("%1 %2").arg(datePart, timePart);

        // 3. Keep your debug statement inside the loop to monitor tracking arrays
        qDebug() << "[Selection Debug] Row:" << row
                 << "Col:" << col
                 << "-> Appending Target Slot String:" << slotString;

        timeslots.append(slotString);
    }

    qDebug() << "[MainWindow] Emitting timeSelectionChanged with" << timeslots.size() << "slots.";

    // 4. Pass the collected payload out across the interface boundary
    emit timeSelectionChanged(timeslots);
}

void MainWindow::onEventMatrixUpdated()
{
    if (!m_event)
    {
        qWarning() << "[MainWindow] m_event is null. Cannot update tableGroupTime matrix.";
        return;
    }

    // 1. Temporarily freeze painting updates to eliminate UI flickering during rewrites
    ui->tableGroupTime->setUpdatesEnabled(false);

    // 2. Build index maps from existing headers for O(1) coordinate resolution inside the loop
    QStringList columnHeaders;
    for (int col = 0; col < ui->tableGroupTime->columnCount(); ++col)
    {
        columnHeaders.append(ui->tableGroupTime->horizontalHeaderItem(col)->text());
    }

    QStringList rowHeaders;
    for (int row = 0; row < ui->tableGroupTime->rowCount(); ++row)
    {
        rowHeaders.append(ui->tableGroupTime->verticalHeaderItem(row)->text());
    }

    // 3. Retrieve maximum attendance weight to accurately calibrate transparency ratios
    int maxVotes = m_event->getMaxVoteCount();
    QList<TimeSlot> timeslots = m_event->getTimeslots();

    // 4. Reset every single slot to a baseline unvoted state first
    for (int row = 0; row < rowHeaders.size(); ++row)
    {
        for (int col = 0; col < columnHeaders.size(); ++col)
        {
            QTableWidgetItem *item = ui->tableGroupTime->item(row, col);
            if (item)
            {
                item->setText("");
                item->setBackground(Qt::transparent);
                item->setToolTip("None");
            }
        }
    }

    // 5. Run linear scan over your active time slot data structure collection O(N)
    for (const TimeSlot &slot : std::as_const(timeslots))
    {
        int totalVotes = slot.getVoteCount();
        if (totalVotes == 0)
        {
            continue; // Skip processing if no one voted for this segment
        }

        // Split the timestamp string "yyyy-MM-dd HH:mm" back into coordinate tracking tokens
        QStringList components = slot.getTime().split(" ");
        if (components.size() < 2)
        {
            continue;
        }

        QString dateStr = components.at(0);
        QString timeStr = components.at(1);

        // Look up target grid layout locations instantly via cached header string structures
        int colIndex = columnHeaders.indexOf(dateStr);
        int rowIndex = rowHeaders.indexOf(timeStr);

        if (colIndex != -1 && rowIndex != -1)
        {
            QTableWidgetItem *item = ui->tableGroupTime->item(rowIndex, colIndex);
            if (item)
            {
                // Display the literal voter quantity count within the layout cell
                item->setText("");

                // Calculate opacity factor dynamically based on max attendance density bounds
                // Alpha scale channels run from 0 (completely invisible) up to 255 (fully solid)
                int alpha = 0;
                item->setToolTip(slot.getVoters().join("\n"));
                if (maxVotes > 0)
                {
                    alpha = (totalVotes * 200) / maxVotes + 55; // Scales alpha cleanly from 55 to 255
                }

                // Apply a rich custom green background color with calculated alpha opacity levels
                QColor dynamicGreen(46, 204, 113, alpha); // #2ECC71 base green palette color code
                item->setBackground(dynamicGreen);
            }
        }
    }

    // 6. Unfreeze drawing pipeline engines to render the fresh analytical graph instantly
    ui->tableGroupTime->setUpdatesEnabled(true);
    ui->tableGroupTime->viewport()->update();
}
void MainWindow::on_btnYourTime_clicked()
{
    // 1. Visually toggle the active button highlights
    ui->btnYourTime->setChecked(true);
    ui->btnGroupTime->setChecked(false);

    // 2. Switch the internal QStackedWidget container to display pageYourTime (Index 0)
    ui->stackedTableContainer->setCurrentIndex(0);
}

void MainWindow::on_btnGroupTime_clicked()
{
    // 1. Visually toggle the active button highlights
    ui->btnGroupTime->setChecked(true);
    ui->btnYourTime->setChecked(false);

    // 2. Refresh data fields before switching panels
    onEventMatrixUpdated();

    // 3. Switch the internal QStackedWidget container to display pageGroupTime (Index 1)
    ui->stackedTableContainer->setCurrentIndex(1);
}
void MainWindow::onVoteUpdated()
{
    QMessageBox::information(
        this,
        "Notification",
        "Someone updated the vote!"
        );
}

void MainWindow::onEventCompleted()
{
    QMessageBox::information(
        this,
        "Notification",
        "Everyone has finished voting!"
        );
}