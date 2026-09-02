# 💊 Smart Medicine Dispenser

An **IoT-based Smart Medicine Dispenser** built using **ESP32** to automatically dispense medicines at scheduled times.

The system allows medicine timings and names to be configured through **Blynk IoT**. At the scheduled time, the corresponding servo motor is activated to dispense the medicine. LEDs, a buzzer, **LCD**, and an ultrasonic sensor are used to indicate and monitor the dispensing process.

## 🎥 Demo

[▶️ Watch the Project Demo](https://youtube.com/shorts/e25hfGl1-iM?si=4Uizltf59lrDZyLe)

## 📸 Project

### Prototype

<img src="./Prototype.jpg" width="400">

### Hardware

<img src="./Hardware.png" width="500">

### Team

<img src="./Team.jpg" width="500">

## ⚙️ How It Works

```text
### Blynk App
    ↓
Set Medicine Name & Time
    ↓
**ESP32** receives the settings
    ↓
Scheduled time is reached
    ↓
Servo motor dispenses medicine
    ↓
**LED** + Buzzer indicate the medicine
    ↓
Ultrasonic sensor detects pickup
    ↓
System returns to normal state
```

## 🔧 Components Used

- **ESP32**
- 4 Servo Motors
- Ultrasonic Sensor
- 16×2 **I2C** **LCD**
- LEDs
- Buzzer
- Push Button
- Wi-Fi
- Blynk IoT

## 💻 Technologies Used

- C++
- Arduino **IDE**
- **ESP32**
- Blynk IoT
- Embedded Systems
- IoT

## ✨ Features

- ⏰ Scheduled medicine dispensing
- 📱 Remote configuration using Blynk
- 💊 Multiple medicine slots
- 🔔 Buzzer notification
- 💡 **LED** indication
- 📺 **LCD** display
- 📏 Ultrasonic sensor for medicine pickup detection
- 📡 Wi-Fi connectivity
- 🔄 Automatic servo control

## 📂 Files

| File            | Description                              |
| --------------- | ---------------------------------------- |
| `code.cpp`      | ESP32 program for the medicine dispenser |
| `Demo.mp4`      | Project working demonstration            |
| `Hardware.png`  | Hardware setup                           |
| `Prototype.jpg` | Project prototype                        |
| `Team.jpg`      | Project team                             |

## 🎯 Purpose

The project is designed to make medicine management easier by automatically dispensing medicines at scheduled times and providing visual and audio notifications.
