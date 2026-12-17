# Python Arduino Interface
This is a repo for controlling Arduino via Python
The Arduino has implemented a word processor to accept command line from serial port, allowing connected devices (such as PC) to control the Arduino directly.
By using Python to format the commands, it could control the Arduino function on the fly.

There are several modes to execute the Python interfaces:
## Command-line Interface (CLI) demo:
- Open Arduino IDE Serial Monitor to interface with the Arduino directly.

## Graphical User Interface (GUI) demo:
- Python GUI: A Python QT could control the connected Arduino via graphical interface (e.g. slider, button, knob).
  - Run main_GUI.py to access the GUI

## AI-assisted interface demo:
- Hand Gesture UI: A hand gesture recognition is implemented on Python to read finger counts via camera and control the Arduino accordingly.
  - Run main.py to access the AI-assisted UI  

## Web UI demo:
- Web UI: A Python Flask banckend is implemented to host a web page and accept POST request to control the Arduino.
  - Go to webUI folder and run backend.py (please install Flask and others if required)

## IoT demo:
- Android app: An Android app is built with MIT App Inventor to control the Arduino through the Internet.
  - download the androidUI.apk to your Android phone and install it.
