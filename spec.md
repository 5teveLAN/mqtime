# 多人約時間協調系統：系統規範文件 (spec.md)

## 1. 專案概述 (Project Overview)

本專案開發一套桌面端應用程式，旨在解決通訊軟體（如 LINE、Messenger）討論時間時訊息混亂、難以統整的問題。系統核心目標是提供一個「**輕量化、免註冊帳號、操作直覺**」的工具，讓使用者透過發起人產生的邀請碼快速加入投票，由系統自動分析推薦最佳時段。

## 2. 技術開發限制 (Technical Constraints)

- **開發環境**：使用 **C++** 作為主要開發語言，並以 **Qt** 框架建構跨平台 GUI。
- **主要平台**：以 **Windows** 為主要開發平台，並具備擴展至 macOS 與 Linux 的潛力。
- **網路架構**：不使用傳統 Client-Server 或 P2P 連線，採用 **MQTT** (Publish/Subscribe) 協定，利用 MQTT Broker 作為資料傳遞的橋樑，以克服 NAT 穿透與伺服器成本問題。
- **資料儲存**：系統不設資料庫，利用 MQTT 的 **保留訊息 (Retained Message)** 功能將活動最新狀態儲存在 Broker 端，確保後進者能立即同步最新資訊。

## 3. 核心邏輯與功能規範 (Core Logic & Functional Rules)

- **身份機制**：使用者分為 **Host (發起人)** 與 **Guest (參與者)**，僅需輸入名稱即可加入，完全無需註冊。
- **邀請規則**：發起人建立活動後，系統需隨機產生一組 **五位數大寫英數字** 邀請碼。
- **時間統計邏輯**：
    - 時間以 **一小時** 為一個區段，提供 24 小時區段供設定。
    - 當發起人決定日期與時間範圍後，系統需自動建立對應數量的可投票時段（例如：3天 × 9小時 = 27 個時段）。
- **投票與推薦機制**：
    - 投票採二元機制：僅區分「可行」或「不可行」。
    - 系統需統計各時段得票數，並**高亮顯示最佳時間**（最多人參加者），同時提供依分數排序的排名清單。
    - 參與者的投票可**覆蓋 (overwrite)**：每次提交時，系統需先清除該使用者的所有舊投票，再重新套用新選擇。

## 4. MQTT 通訊規範 (MQTT Specification)

- **Topic 設計原則**：Topic 名稱必須包含不可猜測的亂數前綴，防止在公開 Broker 上發生碰撞。
- **安全性要求**：由於公開 Broker 內容為明文，所有傳輸的 Payload 必須進行手動加密，以防資料洩漏。
- **狀態同步**：
    - 發布時必須使用 **Retained Message** 機制，確保後加入的 Guest 能立即收到最新活動狀態。
    - 須支援「完整狀態同步」與「增量投票更新」兩種訊息類型，讓 Guest 能正確解析不同階段的資料。
- **Guest 加入流程**：
    - Guest 輸入邀請碼後，**不會立即取得 Event 物件**，而是先建立空白 Event 暫存。
    - Session 建立 Topic 映射並讓 MqttHandler 訂閱該 Topic。
    - MQTT Broker 訂閱成功後，會立即推送該 Topic 上的 Retained Message（若存在）。
    - EventHandler 收到 `event_state` 類型的 Retained Message 後，解析 JSON 還原 Event，然後才觸發 `eventJoinSuccessed`。
    - 若逾時（預設 5 秒）未收到 Retained Message，則觸發 `eventJoinFailed`，提示邀請碼無效。

## 5. 使用者界面流程 (UI Workflow)

系統需嚴格遵循以下四階段介面流程：

- **MQTT 設定頁**：從左上角開啟，用於設定 Broker 地址、埠號、帳號及密碼。（預留功能，預設使用公開 Broker）
- **入口頁面 (Page 1)**：輸入個人用戶名，並選擇 Host（建立活動）或 Guest（加入活動）。
- **設定/加入頁 (Page 2)**：
    - **Host**：設定活動名稱、選擇日期（支援多選）、時間範圍。
    - **Guest**：輸入五位數邀請碼加入活動。
- **投票與結果頁 (Page 3)**：
    - 顯示邀請碼、提供「個人時間」(Your Time) 與「團體時間」(Group Time) 兩個分頁。
    - Your Time：可多選時間格子，提交後覆蓋個人投票。
    - Group Time：以視覺化方式（如顏色深淺）顯示各時段的投票熱度，滑鼠懸停可查看投票者名單。
    - 收到其他參與者的更新時，Group Time 需自動刷新。

## 6. 待完成項目 (Remaining Work)

- **加密模組**：Payload 目前為明文，需實作對稱式加密（如 AES）後再發布。
- ~~**Guest 實際加入邏輯**：目前 Guest 加入時尚未從 MQTT 取得完整 Event 狀態。~~ ✅ 已實作：Guest 訂閱 Topic 後等待 Retained Message，收到後才觸發 `eventJoinSuccessed`。
- **MQTT 設定頁 UI**：設定 Broker 地址、埠號、帳密的界面尚未實作。
- **本地持久化**：可考慮加入離線暫存機制，避免每次啟動都需重新同步。
- **投票排名清單 UI**：依分數排序的排名清單尚未顯示於介面中。
