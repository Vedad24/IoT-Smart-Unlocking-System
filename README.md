# IoT Smart Unlocking System 🚪🔐

Over the internet security solution that allows users to manage and monitor door locks via a .NET backend and IoT hardware.


## ✨ Features
* **Camera view:** Camera takes a photo when somebody is near the door.
* **Remote Unlock:** Trigger the door lock from anywhere via the API.
* **Access Logging:** Real-time tracking of lock activity.
* **Database Integration:** Persistent storage using EF Core.

## 🛠 Tech Stack
* **Backend:** .NET 8 / ASP.NET Core Web API
* **Database:** SQLite
* **Hardware:** ESP32 / ArduinoIDE

## Schema
<img width="1116" height="662" alt="Screenshot 2026-01-31 121330" src="https://github.com/user-attachments/assets/fb82733a-42ac-4390-aaef-c3a27e120812" />

## ⚙️ Setup Instructions

### 1. Prerequisites
* .NET 8 SDK
* EF Core Tools

### 2. Backend Installation
1.  **Clone the repo:**
    ```bash
    git clone [https://github.com/Vedad24/IoT-Smart-Unlocking-System.git](https://github.com/Vedad24/IoT-Smart-Unlocking-System.git)
    cd IoT-Smart-Unlocking-System
    ```
2.  **Update Database:**
    ```bash
    dotnet ef database update
    ```
3.  **Run the API:**
    ```bash
    dotnet run
    ```

## 📜 License
Distributed under the MIT License.
