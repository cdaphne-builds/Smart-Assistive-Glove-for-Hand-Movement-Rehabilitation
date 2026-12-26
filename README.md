# Smart Assistive Glove for Hand Movement Rehabilitation

## 1. Project Overview

The Smart Assistive Glove is a low-cost wearable rehabilitation system designed to assist individuals with limited hand mobility. It monitors hand movements using sensors and provides pneumatic assistance to support finger bending and straightening.

The system uses an ESP32 microcontroller to process sensor readings, control the pneumatic mechanism and communicate with a web-based dashboard for real-time monitoring and control.

## 2. Project Objectives

- Assist hand and finger movements during rehabilitation.
- Monitor hand movements using motion sensing.
- Provide pneumatic assistance.
- Enable real-time monitoring through a web dashboard.
- Provide automatic and manual pneumatic control.

## 3. Hardware Components

- ESP32 Development Board
- MPU6050 Motion Sensor
- Force Sensitive Resistor (FSR)
- L298N Motor Driver
- Relay Module
- DC Air Pump
- Two Solenoid Valves
- Rehabilitation Glove

## 4. Technologies Used

- Arduino IDE
- Embedded C/C++
- ESP32 Microcontroller
- Sensor Interfacing
- Wi-Fi Communication
- HTML
- CSS
- JavaScript

## 5. Hardware Connections

The ESP32 acts as the main controller and interfaces with the sensors and actuator control modules.

| Component | ESP32 Pin |
|---|---|
| MPU6050 SDA | GPIO 21 |
| MPU6050 SCL | GPIO 22 |
| Force Sensitive Resistor | GPIO 34 |
| L298N ENA | GPIO 25 |
| L298N IN1 | GPIO 26 |
| L298N IN2 | GPIO 27 |
| Relay Module IN | GPIO 32 |

**Actuator Connections:**
- The L298N motor driver controls the DC air pump.
- The relay module controls the solenoid valve arrangement.
- The pneumatic tubing connects the air pump, valves and rehabilitation glove.

## 6. System Architecture

The project follows the architecture:

**Sense → Process → Assist → Monitor**

- **Sense:** MPU6050 monitors hand movement, while the Force Sensitive Resistor measures pressure.
- **Process:** ESP32 processes sensor readings and identifies hand movement states.
- **Assist:** The air pump and solenoid valves provide pneumatic assistance.
- **Monitor:** A web-based dashboard displays real-time sensor information and provides control options.

## 7. Working Principle

1. The MPU6050 captures hand movement data.
2. The ESP32 processes the sensor readings and calculates the hand movement angle.
3. Hand movement is classified into three states: Straight, Half Folded and Fully Folded. The corresponding bend percentage is displayed on the web dashboard.
4. The Force Sensitive Resistor measures applied pressure, and its readings are displayed on the dashboard.
5. The ESP32 controls the air pump through the L298N motor driver.
6. The relay module controls the solenoid valve arrangement for air supply and release.
7. The web dashboard provides four operating modes: AUTO, HOLD, INFLATE and DEFLATE.
8. Sensor information is transmitted over Wi-Fi for real-time monitoring and control.
   
## 8. Key Features

- Real-time hand movement monitoring.
- Three-state hand movement classification.
- Pneumatic finger assistance.
- Web-based real-time monitoring dashboard.
- Automatic and manual pneumatic control modes.
- Adjustable pump speed.
- Pressure monitoring.
- Mobile-friendly dashboard interface.

## 9. My Contribution

- Worked on hardware assembly and integration.
- Integrated the ESP32 with the MPU6050 motion sensor and Force Sensitive Resistor.
- Worked on connecting the motor driver, relay module, air pump and solenoid valves.
- Contributed to hardware testing and troubleshooting.

## 10. Project Images

### Hardware Prototype

![Hardware Prototype](Hardware-Prototype.jpeg)



### Hardware Prototype with Web Dashboard

![Hardware Prototype with Web Dashboard](Hardware-Prototype-with-Web-Dashboard.jpeg)


### Web Dashboard

![Web Dashboard](Web-Dashboard.jpeg)




## 11. Project Information

- **Project Type:** Final Year Major Project
- **Institution:** East Point College of Engineering and Technology
- **Project Status:** Completed Academic Prototype

## 12. Disclaimer

This project is an academic prototype developed for educational and rehabilitation research purposes. It is not a certified medical device and is not intended to replace professional medical rehabilitation equipment.
