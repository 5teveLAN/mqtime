# 系統架構與設計藍圖 (architecture.md)

## 一、 系統初始化架構圖

系統採用層級化的物件建立流程，由主程式起始並逐層初始化核心組件。

### 1.1 物件建立順序 (Initialization Steps)

1. **Main** 建立 `mainWindow` 與 `session`。
2. **Session** 的建構子執行 `start()` 函式。
3. **Start()** 進一步建立 `mqttHandler` 與 `eventHandler`。
4. **EventHandler** 最後負責建立核心邏輯物件 `event`。

### 1.2 架構關聯圖 (DOT 結構說明)

```dot
digraph Architecture {
    Main -> MainWindow;
    Main -> Session;
    Session -> MqttHandler;
    Session -> EventHandler;
    EventHandler -> Event;
}
```

_(註：根據來源資料，`session` 是系統中樞，管理 `m_username` 與連線狀態，並持有網路與邏輯處理器。)_

---

## 二、 核心業務邏輯流程圖

系統的核心運作分為「活動建立」與「投票處理」兩個主要流程。

### 2.1 建立活動與時間表流程 (Schedule Creation)

當發起人 (Host) 在 UI 決定日期與時間範圍後，系統會自動生成對應的時間格。

```mermaid
graph TD
    A[Host 決定日期與時間範圍] --> B[Event 執行 createSchedule]
    B --> C{建立對應數量 TimeSlot}
    C --> D[例如: 3天 x 9小時 = 27 個物件]
```

在此流程中，系統會自動產生可投票的時間清單，並透過 MQTT 發布初始設定。

### 2.2 投票與資料更新流程 (Voting & Data Sync)

當參與者在 UI 上選取時間並按下確認後，系統會執行以下邏輯來更新統計數據：

```mermaid
graph TD
    UI[UI 選取日期/時間格子] -->|傳送 User 與編號| E[Event 執行 voteAvailableTimes]
    E --> F[呼叫 TimeSlot.addVote]
    F --> G[更新分數 score 並記錄投票者名單 voters]
    G --> H[MqttHandler 發布加密 Payload 訊息]
```

在 `TimeSlot` 物件內部，`addVote(user)` 會將使用者加入名單並同步增加分數，確保 `score` 與名單長度完全一致。

---

## 三、 模組職責說明

### 3.1 Session (中樞層)

- **管理身份**：處理使用者名稱 (`m_username`) 及判斷是 Host 或 Guest。
- **邀請機制**：產生五位數隨機大寫英數字邀請碼。
- **連結維護**：透過 `initConnections()` 串接 UI 訊號與各模組間的槽函式。

### 3.2 MqttHandler (網路層)

- **連線管理**：記錄 Broker 地址、埠號與帳密，負責 `connectToBroker()`。
- **資料傳輸**：執行 `subscribeToTopic()` 接收訊息與 `publishMessage()` 發送加密資料。
- **狀態同步**：利用保留訊息 (Retained Message) 功能，確保新加入的 Guest 能立即收到最新活動狀態。

### 3.3 Event & TimeSlot (邏輯層)

- **Event**：系統核心，存放活動名稱 (`title`)、發起人 (`creator`) 與所有時間選項。
- **TimeSlot**：代表一個小時的區段，包含 `time`、`score` 及 `voters` 名單。
- **最佳時間**：提供 `getBestTime()` 函式，回傳分數最高的時間格作為推薦結果。

## 四、 網路通訊策略

- **Topic 設計**：建立獨特且複雜的多層級路徑以防止碰撞 (如 `device/A8F29C/temp`)。
- **安全性**：由於公開 Broker 內容為明文，Payload 發布前必須進行手動加密。
- **訊息格式**：Guest 需能解析「初始日期範圍」與「已有人投票」兩種不同的保留訊息格式。