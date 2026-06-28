# 系統架構與設計藍圖 (architecture.md)

## 目錄 (Table of Contents)

- [一、 系統初始化架構圖](#一-系統初始化架構圖)
  - [1.1 物件建立順序](#11-物件建立順序-initialization-steps)
  - [1.2 架構關聯圖](#12-架構關聯圖)
- [二、 核心業務邏輯流程](#二-核心業務邏輯流程)
  - [2.1 建立活動與時間表流程](#21-建立活動與時間表流程-schedule-creation)
  - [2.2 投票與資料更新流程](#22-投票與資料更新流程-voting--data-sync)
- [三、 模組職責與 API](#三-模組職責與-api)
  - [3.1 Session (中樞層)](#31-session-中樞層)
  - [3.2 MqttHandler (網路層)](#32-mqttHandler-網路層)
  - [3.3 EventHandler (邏輯層)](#33-eventhandler-邏輯層)
  - [3.4 Event (資料層)](#34-event-資料層)
  - [3.5 TimeSlot (資料層)](#35-timeslot-資料層)
  - [3.6 MainWindow (UI 層)](#36-mainwindow-ui-層)
- [四、 Signal/Slot 跨層通訊架構](#四-signalslot-跨層通訊架構)
  - [4.1 訊號對照表](#41-訊號對照表)
  - [4.2 資料流通訊序列](#42-資料流通訊序列)
- [五、 網路通訊協定](#五-網路通訊協定)
  - [5.1 Topic Mapping 演算法](#51-topic-mapping-演算法)
  - [5.2 JSON 訊息格式](#52-json-訊息格式)
  - [5.3 MQTT 連線策略](#53-mqtt-連線策略)
  
## 一、 系統初始化架構圖

系統採用層級化的物件建立流程，由主程式起始並逐層初始化核心組件。

### 1.1 物件建立順序 (Initialization Steps)

1. **Main** 建立 `MainWindow` 與 `Session`。
2. **Session** 的建構子建立 `MqttHandler` 與 `EventHandler`。
3. **EventHandler** 最後負責操作核心邏輯物件 `Event`。

### 1.2 架構關聯圖



_(註：`Session` 是系統中樞，管理使用者名稱與連線狀態，並持有網路與邏輯處理器。)_

---

## 二、 核心業務邏輯流程

### 2.1 建立活動與時間表流程 (Schedule Creation)

```mermaid
graph TD
    A[Host 決定日期與時間範圍] --> B[Event 建立對應數量 TimeSlot]
    B --> C[例如: 3天 x 9小時 = 27 個時段]
    C --> D[EventHandler 發布初始 event_state\n作為 Retained Message]
    D --> E[Broker 儲存此訊息]
    E --> F[後續 Guest 訂閱 Topic 時\n立即收到完整活動資料]
```

> **要點**：Host 建立活動後會立即發布一次完整 `event_state` 作為 Retained Message，確保後續加入的 Guest 能透過 MQTT 機制取得活動資料。

### 2.2 投票與資料更新流程 (Voting & Data Sync)

```mermaid
graph TD
    UI[UI 選取日期/時間格子] --> E[Event 執行投票]
    E --> F[更新 TimeSlot 投票者名單]
    F --> G[MqttHandler 發布完整 event_state]
    G --> H[其他參與者收到後更新 Group Time]
```

### 2.3 Guest 加入並同步流程 (Guest Join & Sync)

Guest 加入時並非直接取得 Event 物件，而是透過 MQTT 的 Retained Message 機制被動接收：

```mermaid
graph TD
    A[Guest 輸入邀請碼] --> B[EventHandler 建立空白 Event 暫存]
    B --> C[Session 建立 Topic 映射]
    C --> D[MqttHandler 訂閱 Topic]
    D --> E{收到 Retained Message?}
    E -->|是: event_state| F[EventHandler 解析 JSON 還原 Event]
    E -->|否: 逾時未收到| G[EventHandler 觸發 eventJoinFailed]
    F --> H[emit eventJoinSuccessed]
    H --> I[MainWindow: initializeTimeTables + 切換至 page_3]
    G --> J[MainWindow: 顯示錯誤訊息]
```

---

## 三、 模組職責與 API

### 3.1 Session (中樞層)

- 管理使用者名稱 (`m_username`) 及角色（Host／Guest）。
- 透過 `initConnections()` 串接 UI 訊號與各模組間的槽函式。
- 呼叫 `setupTopicMapping(inviteCode)` 建立邀請碼到 MQTT Topic 的映射。

### 3.2 MqttHandler (網路層)

**公開方法**：

| 方法 | 說明 |
|------|------|
| `setBrokerAddress / setBrokerPort` | 設定 Broker 連線資訊 |
| `setClientCredentials` | 設定 MQTT 帳號密碼 |
| `setClientId` | 設定自訂 Client ID |
| `setTopic` | 設定訂閱／發布 Topic（自動取消舊訂閱） |
| `connectToBroker / disconnectFromBroker` | 連線／斷線 |
| `subscribeToTopic / unsubscribeFromTopic` | 訂閱／取消訂閱（QoS 1） |
| `publishMessage(topic, message)` | 發布保留訊息（QoS 1, Retained = true） |

**行為**：
- 底層使用 `QMqttClient`。
- 每 30 秒檢查連線狀態，中斷時自動重連。
- 收到 Broker 訊息時經由 `handleMessage` 轉發 `mqttMessageReceived` 訊號。

### 3.3 EventHandler (邏輯層)

**公開方法**：

| 方法 | 說明 |
|------|------|
| `generateInviteCode()` | 產生 5 位大寫英數字隨機邀請碼 |
| `serializeEventToJson()` | 將 Event 序列化為 JSON |
| `deserializeEventFromJson(data)` | 從 JSON 還原 Event |
| `publishEventState()` | 將 Event 完整狀態發布至 MQTT |

**公開槽函式**：

| 槽函式 | 對應訊號 | 說明 |
|--------|----------|------|
| `onCreateEventSubmitted(name, dates, startTime, endTime)` | `MainWindow::createEventSubmitted` | 建立 Event、產生時段與邀請碼 |
| `onJoinEventSubmitted(inviteCode)` | `MainWindow::joinEventSubmitted` | 建立空白 Event，觸發 Session 訂閱 MQTT Topic，等待 Retained Message 還原 Event |
| `onTimeSelectionChanged(timeSlots)` | `MainWindow::timeSelectionChanged` | 清除舊投票 → 套用新投票 → 發布 MQTT |
| `onMqttMessageReceived(topic, message)` | `MqttHandler::mqttMessageReceived` | 解析 JSON → 更新 Event → 觸發 UI 更新 |

### 3.4 Event (資料層)

**公開方法**：

| 方法 | 說明 |
|------|------|
| `setTitle / setCreator / setSelectedDates / setTimeRange` | 設定活動基本資訊 |
| `addParticipant(name)` | 新增參與者 |
| `addTimeSlot(time)` | 新增時段（格式 `"yyyy-MM-dd HH:mm"`） |
| `vote(user, time)` | 使用者對某時段投票（同步更新 Participant 與 TimeSlot） |
| `clearUserVotes(user)` | 清除某使用者的所有投票記錄 |
| `getMaxVoteCount()` | 取得所有時段中最高票數 |
| `getBestTimes()` | 回傳最高票的時段清單 |
| `toJson() / fromJson(data)` | JSON 序列化／反序列化 |

### 3.5 TimeSlot (資料層)

| 方法 | 說明 |
|------|------|
| `addVote(user)` | 新增投票者 |
| `removeVote(user)` | 移除投票者 |
| `getTime()` | 取得時段時間字串 |
| `getVoters()` | 取得投票者名單 |
| `getVoteCount()` | 取得投票人數 |

### 3.6 MainWindow (UI 層)

**公開槽函式**：

| 槽函式 | 對應訊號 | 行為 |
|--------|----------|------|
| `onRoleSetupSuccessed(bool isHost)` | `Session::roleSetupSuccessed` | 切換至 Page 2 |
| `onEventCreationSuccessed(inviteCode, event*)` | Session 中介 | 顯示邀請碼、初始化表格、切換至 Page 3 |
| `onEventJoinSuccessed(event*)` | Session 中介 | 初始化表格、切換至 Page 3 |
| `onEventJoinFailed()` | `EventHandler::eventJoinFailed` | 顯示「邀請碼無效」錯誤訊息 |
| `onEventMatrixUpdated()` | `EventHandler::eventMatrixUpdated` | 重新繪製 Group Time 表格熱度圖 |

---

## 四、 Signal/Slot 跨層通訊架構

### 4.1 訊號對照表

#### Page 1 — 身份設定

| 訊號 | 發送者 → 接收者 | 觸發時機 |
|------|----------------|----------|
| `roleSelected(username, isHost)` | MainWindow → Session | 點擊 Host 或 Guest 按鈕 |
| `roleSetupSuccessed(bool isHost)` | Session → MainWindow | 身份設定完成 |

#### Page 2 (Host) — 建立活動

| 訊號 | 發送者 → 接收者 | 觸發時機 |
|------|----------------|----------|
| `createEventSubmitted(name, dates, startTime, endTime)` | MainWindow → EventHandler | 點擊「建立活動」 |
| `eventCreationSuccessed(inviteCode, event*)` | EventHandler → Session → MainWindow | 活動建立成功 |

#### Page 2 (Guest) — 加入活動

| 訊號 | 發送者 → 接收者 | 觸發時機 |
|------|----------------|----------|
| `joinEventSubmitted(inviteCode)` | MainWindow → EventHandler | 點擊「進入活動」 |
| `mqttMessageReceived(topic, message)` | MqttHandler → EventHandler | 訂閱後收到 Retained Message（完整 event_state） |
| `eventJoinSuccessed(event*)` | EventHandler → Session → MainWindow | EventHandler 解析 Retained Message 成功 |
| `eventJoinFailed()` | EventHandler → MainWindow | 逾時未收到 Retained Message 或內容無效 |

#### Page 3 — 投票與結果

| 訊號 | 發送者 → 接收者 | 觸發時機 |
|------|----------------|----------|
| `timeSelectionChanged(timeSlots)` | MainWindow → EventHandler | 點擊「送出」 |
| `eventMatrixUpdated()` | EventHandler → MainWindow | 投票或 MQTT 更新完成 |

#### MQTT 層

| 訊號 | 發送者 → 接收者 | 觸發時機 |
|------|----------------|----------|
| `mqttConnectionEstablished()` | MqttHandler → Session | 成功連線 Broker |
| `mqttConnectionLost()` | MqttHandler → Session | 與 Broker 斷線 |
| `mqttMessageReceived(topic, message)` | MqttHandler → EventHandler | 收到 Topic 訊息 |
| `mqttErrorOccurred(error)` | MqttHandler → Session | MQTT 錯誤 |
| `mqttSettingsChanged()` | MqttHandler → (預留) | Broker 設定更新 |

### 4.2 資料流通訊序列

```mermaid
sequenceDiagram
    participant UI as MainWindow
    participant S as Session
    participant EH as EventHandler
    participant E as Event
    participant M as MqttHandler

    Note over UI,M: === Host 建立活動 ===
    UI->>S: roleSelected(username, isHost)
    S-->>UI: roleSetupSuccessed(isHost)
    UI->>EH: createEventSubmitted(name, dates, start, end)
    EH->>E: 設定 Event 屬性
    EH->>EH: generateInviteCode()
    EH-->>S: eventCreationSuccessed(code, event)
    S->>M: setupTopicMapping(code)       // 1. 先訂閱 Topic
    S->>EH: publishEventState()          // 2. 再發布初始 Retained Message
    EH->>M: publishMessage(topic, json)
    Note over M: Broker 儲存 Retained Message，\n後續 Guest 訂閱時能立即收到
    S->>UI: onEventCreationSuccessed(code, event)

    Note over UI,M: === Guest 加入活動（等待 Retained Message） ===
    UI->>EH: joinEventSubmitted(inviteCode)
    EH->>E: 建立空白 Event 暫存
    EH-->>S: 通知 Session 準備訂閱
    S->>M: setupTopicMapping(code)
    M->>M: subscribeToTopic()
    Note over M: 訂閱成功後 Broker 立即推送 Retained Message
    M->>EH: mqttMessageReceived(topic, event_state)
    EH->>E: deserializeEventFromJson()
    EH-->>S: eventJoinSuccessed(event)
    S->>UI: onEventJoinSuccessed(event)
    Note over UI: 初始化表格並切換至 page_3

    Note over UI,M: === 投票 ===
    UI->>EH: timeSelectionChanged(slots)
    EH->>E: clearUserVotes(user)
    EH->>E: vote(user, slot)
    EH->>M: publishEventState()
    EH-->>UI: eventMatrixUpdated()

    Note over UI,M: === MQTT 同步 ===
    M->>EH: mqttMessageReceived(topic, payload)
    EH->>E: deserializeEventFromJson()
    EH-->>UI: eventMatrixUpdated()
```

---

## 五、 網路通訊協定

### 5.1 Topic Mapping 演算法

```
邀請碼 "A8F29"
     ↓ SHA-256
"a1b2c3d4e5f6..."
     ↓ 取前 8 位 hex
"a1b2c3d4"
     ↓ 組合
"mqtime/a1b2c3d4/A8F29"
```

實作位於 `Session::setupTopicMapping()`：
- 使用 `QCryptographicHash::Sha256` 對邀請碼做 hash
- `.toHex().left(8)` 取前 8 位十六進位字串
- 組合為 `mqtime/{hash_prefix}/{invite_code}`

此設計確保僅知道邀請碼無法直接推測 Topic 名稱，防止碰撞。

### 5.2 JSON 訊息格式

#### 完整狀態同步 (`event_state`)

```json
{
  "type": "event_state",
  "event": {
    "title": "Team Meeting",
    "creator": "Alice",
    "startTime": "09:00",
    "endTime": "18:00",
    "dates": ["2025-01-15", "2025-01-16", "2025-01-17"],
    "participants": [
      {
        "name": "Alice",
        "availableTimes": ["2025-01-15 10:00", "2025-01-15 11:00"]
      }
    ],
    "slots": [
      {
        "time": "2025-01-15 09:00",
        "voters": ["Alice"]
      }
    ]
  }
}
```

#### 增量投票更新 (`vote_update`) — 預留格式，尚未實作

> **實際狀態**：目前投票後一律發布完整 `event_state`，`vote_update` 格式已定義但 `publishEventState()` 尚未使用。未來可做為效能優化選項。

**簡單來說**：`event_state` 是每次有變動時把「整份活動資料」全部重新發送一次（內容完整但較肥）；而 `vote_update` 只發「誰投了哪些時段」的變動部分（很輕量，但接收方需要搭配既有的完整狀態才能還原最新全貌）。目前系統為了簡單穩定，採用全量發布的 `event_state`；未來若活動規模變大（時段多、參與者多），再實作增量更新來減少網路流量。

```json
{
  "type": "vote_update",
  "user": "Bob",
  "slots": ["2025-01-15 10:00", "2025-01-16 14:00"]
}
```

### 5.3 MQTT 連線策略

- **預設 Broker**：`broker.hivemq.com:1883`
- **QoS**：1（至少一次傳送）
- **Retained**：`true`，確保後加入者立即收到最新狀態
- **自動重連**：每 30 秒檢查，斷線時自動重新連線

