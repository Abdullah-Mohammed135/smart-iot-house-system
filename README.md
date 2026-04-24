# Smart IoT House System

## Project Description

Smart IoT House System is a web-based Internet of Things project that allows users to monitor and control smart house devices using an ESP32, sensors, actuators, and a Flask web dashboard. The project connects real hardware components such as a DHT temperature and humidity sensor, PIR motion sensor, push button, relay, buzzer, RGB LED, and two servo motors to an ESP32 microcontroller. The ESP32 communicates through Wi-Fi with a Flask server, which provides a dashboard for controlling devices and viewing live sensor data.

The main goal of this project is to build a practical smart home prototype that demonstrates hardware control, web development, database logging, and user interaction through a clean dashboard interface. The system can control a fan or bulb using a relay, open and close a garage door using a servo motor, open and close a window using another servo motor, detect motion using a PIR sensor, read temperature and humidity using the DHT sensor, and control RGB lighting.

This project was designed as a final project to combine embedded systems, IoT communication, web programming, and database usage in one complete application.

## Features

- Live temperature and humidity monitoring
- Motion detection using PIR sensor
- Manual control for relay, buzzer, RGB LED, and servo motors
- Garage door control using Servo 1
- Window control using Servo 2
- Activity logging using SQLite database
- Login page for basic access protection
- Dashboard pages for control, statistics, about, and activity logs
- Responsive web interface using HTML, CSS, and JavaScript
- ESP32 Wi-Fi communication with Flask API

## Project Files

```text
smarthouse/
│
├── app.py
├── init_db.py
├── database.db
├── requirements.txt
│
├── ESP_Code
│   └── ESP.ino
│
├── templates/
│   ├── login.html
│   ├── index.html
│   ├── stats.html
│   ├── about.html
│   └── activity.html
│
├── static/
│   ├── style.css
│   ├── script.js
│   ├── common.js
│   └── image/
│       └── SH.png
│
└── README.md