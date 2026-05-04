# Smart IoT House System

## Video Demo

https://youtu.be/hyKuz3JgQg4

## Project Description

The Smart IoT House System is a full-stack Internet of Things (IoT) application that allows users to monitor and control different home devices remotely through a web dashboard. It combines hardware components such as sensors and actuators with a Flask-based backend to create smooth interaction between physical devices and a digital control panel.

The main goal of this project is to simulate a smart home environment where users can automate and control lighting, security, and environmental monitoring. An ESP32 microcontroller acts as the central hardware unit and communicates with the Flask server over Wi-Fi. The server then provides a user-friendly dashboard where controls and sensor readings are displayed in real time.

This project demonstrates the integration of embedded systems, networking, web development, and database management in one application. It is designed to reflect a practical IoT solution with modularity and room for future expansion.

## System Architecture

```text
Sensors & Actuators -> ESP32 -> Wi-Fi -> Flask Backend -> Web Dashboard
```

- The ESP32 reads data from sensors and controls actuators.
- The Flask backend works as the API server that receives and sends data.
- The web dashboard provides user interaction, device control, and live visualization.

This layered structure makes the system easier to maintain, test, and extend.

## Hardware Components

The project uses the following hardware components:

- ESP32 microcontroller
- DHT11 sensor for temperature and humidity monitoring
- PIR motion sensor for movement detection
- Relay module to control a fan or light bulb
- Passive buzzer for alerts and notifications
- RGB LED for lighting control
- Push button for manual input
- Servo motor 1 for garage door control
- Servo motor 2 for window control

Each component is connected to dedicated ESP32 GPIO pins and controlled through embedded code.

## Features

- Real-time temperature and humidity monitoring
- Motion detection using the PIR sensor
- Manual control of relay, buzzer, RGB LED, and servo motors
- Garage door control through Servo 1
- Window control through Servo 2
- Automatic mode for smart responses
- Web-based dashboard for remote access
- Activity logging with SQLite
- Basic login system for authentication
- Responsive interface built with HTML, CSS, and JavaScript

## Project Structure

```text
smart_house/
├── app.py
├── init_db.py
├── database.db
├── requirement.txt
├── README.md
├── Circuit Connection.pdf
├── ESP_Code/
│   └── ESP.ino
├── templates/
│   ├── login.html
│   ├── index.html
│   ├── stats.html
│   ├── about.html
│   └── activity.html
└── static/
    ├── style.css
    ├── script.js
    ├── common.js
    └── image/
        └── SH.png
```

## File Descriptions

### `app.py`

The main Flask application. It handles routing, API endpoints, communication with the ESP32, authentication, and database operations. It is also responsible for logging system activity.

### `init_db.py`

Initializes the SQLite database and creates the required tables for logs and system events.

### `database.db`

Stores activity logs, sensor data, and device actions with timestamps.

### `requirement.txt`

Lists the Python dependencies needed to run the project.

### `ESP_Code/ESP.ino`

Contains the ESP32 program responsible for reading sensor data, controlling actuators, and sending requests to the Flask backend over Wi-Fi.

### `templates/`

Contains the HTML pages used by the web interface:

- `login.html` for the login page
- `index.html` for the main dashboard
- `stats.html` for sensor statistics
- `about.html` for project information
- `activity.html` for system logs

### `static/`

Contains frontend resources:

- `style.css` for the visual design
- `script.js` for dashboard interaction and API calls
- `common.js` for shared JavaScript logic
- `image/SH.png` for the project image/logo

## Design Decisions

- Flask was chosen because it is lightweight, simple, and well suited for small IoT web applications.
- SQLite was selected because it is fast, serverless, and easy to integrate without extra configuration.
- ESP32 was used because it includes built-in Wi-Fi, has enough processing power, and supports many sensors and actuators.
- The project follows a modular structure so the hardware, backend, and frontend can be developed independently.
- The user interface uses a modern smart-home style to make the dashboard more intuitive and appealing.

## Challenges Faced

- Maintaining stable communication between the ESP32 and Flask server over Wi-Fi required careful handling of requests and delays.
- Coordinating multiple sensors and actuators at the same time while keeping the system responsive added complexity.
- Updating dashboard data in real time required asynchronous JavaScript requests for smoother interaction.

## Future Improvements

- Add mobile application support
- Use MQTT for faster and more scalable communication
- Integrate a camera with AI-based monitoring
- Improve authentication using JWT
- Deploy the system to a cloud server
- Add voice control features

## How to Run

1. Install dependencies:

```bash
pip install -r requirement.txt
```

2. Initialize the database:

```bash
python init_db.py
```

3. Run the Flask server:

```bash
python app.py
```

4. Open the application in your browser:

```text
http://127.0.0.1:5000
```

Make sure the ESP32 and your computer are connected to the same Wi-Fi network.

## Author

- Name: Abdullah Mohammed Al-Dhahab
- GitHub: `Abdullah-Mohammed135`
- edX: `Mech_AMG`
- Date: April 2026
