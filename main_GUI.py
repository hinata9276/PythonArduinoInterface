
import sys, time
import serial
from PyQt5.QtWidgets import (
    QApplication, QWidget, QVBoxLayout, QHBoxLayout,
    QLabel, QSlider, QDial, QPushButton
)
from PyQt5.QtCore import Qt

logo = "############ ####       #########  ##*#   ##*###*##   #######*******##\n\
##################   ############# ####   #####*####  ###############*\n\
    ####   #######   #####   ##### ####   #####*#*## ######   ####    \n\
    ####  #########  ###########   ####   #####*#*###**####   ####    \n\
    #### ########### ##########    ####   #####*######*####   ####    \n\
    #### ########### #####  #####  #########*##############   ####    \n\
    ########     #######     #####  ######### #############   ####    \n\
                               #####           ##                     \n\
                                 #######   ####                       \n\
                                     #######          \n"

author="Real-time Hand Gesture Interface\n\
Designed by: Dr Lee Yang Yang\n\
Last modified: 16 Dec 2026\n\
Version: 1.0\n\
Description : This is a program to control LED blinking / servo via GUI.\n"

print(logo,author)

# ==========================================
# Arduino Serial Configuration
# ==========================================
port = input("Enter Arduino serial port (e.g. COM3 or /dev/ttyUSB0): ")
baud = input("Enter baudrate (e.g., 115200): ")
isESP = input("Is ESP32 board? (y/n): ")
if not port or not baud:
    print("Serial port and baudrate are required. Exiting.")
    exit(1)
else:
    baud = int(baud)
    
mode = 0
while (mode < 1 or mode > 2):
    mode = int(input("Choose mode (1 = blink, 2 = servo): "))
try:
    arduino = serial.Serial(port, baud, timeout=1)
    '''
    if isESP == 'y' or 'Y':
        # Prevent ESP32 auto-reset when opening serial port
        arduino.setDTR(False)
        arduino.setRTS(False)

        print("Wait for ESP32 to complete reset...")
        time.sleep(2)
        print(f"Connected to ESP32 on {port}")
    else:
    '''
    time.sleep(2)  # Wait for Arduino reset
    print("Connected to Arduino:", port)
except Exception as e:
    print(f"Failed to open serial port: {e}")
    print("Exiting!")
    exit(1)

# ==========================================
# GUI definition
# ==========================================
class LEDControl(QWidget):
    def __init__(self):
        super().__init__()

        if mode == 1:
            self.setWindowTitle("LED Blink Frequency")
            self.value_label = QLabel("Frequency: 1 Hz")
        else:
            self.setWindowTitle("Servo speed control")
            self.value_label = QLabel("Speed: 0 %")
        self.setFixedSize(600, 350)
        layout = QVBoxLayout()
        self.value_label.setAlignment(Qt.AlignCenter)
        layout.addWidget(self.value_label)

        controls = QHBoxLayout()

        # Horizontal slider
        self.slider = QSlider(Qt.Horizontal)
        if mode == 1:
            self.slider.setRange(1, 500)    #0.1 to 50 Hz
            self.slider.setValue(10)        #10/10=1Hz
        else:
            self.slider.setRange(0, 1000)   #0 to 100%
            self.slider.setValue(0)
        self.slider.valueChanged.connect(self.update_frequency)
        controls.addWidget(self.slider, 1)

        # Rotary knob
        self.knob = QDial()
        if mode == 1:
            self.knob.setRange(1, 500)
            self.knob.setValue(10)
        else:
            self.knob.setRange(0, 1000)
            self.knob.setValue(0)
        self.knob.setNotchesVisible(True)
        self.knob.valueChanged.connect(self.update_frequency)
        self.knob.setFixedSize(240, 240)
        controls.addWidget(self.knob)

        # Buttons
        if mode == 2:
            # Start / Stop toggle button
            self.toggle_btn = QPushButton("Disarmed")
            self.toggle_btn.setCheckable(True)
            self.toggle_btn.clicked.connect(self.toggle_function)

            layout.addWidget(self.toggle_btn)

        layout.addLayout(controls)
        self.setLayout(layout)
            
    def update_frequency(self, value):
        value = value/10
        self.slider.blockSignals(True)
        self.knob.blockSignals(True)

        self.slider.setValue(int(value*10))
        self.knob.setValue(int(value*10))

        self.slider.blockSignals(False)
        self.knob.blockSignals(False)

        if mode == 1:
            self.value_label.setText(f"Frequency: {value} Hz")
            arduino.write(f"blink freq {float(value)}\n".encode())
            print(f"blink freq {float(value)}")
        else:
            self.value_label.setText(f"Speed: {value} %")
            period = 1000 + 1000 * value/100
            arduino.write(f"servo pulse {int(period)}\n".encode())
            print(f"servo pulse {int(period)}")

    def toggle_function(self, checked):
        if checked:
            self.toggle_btn.setText("Armed")
            arduino.write(f"servo arm\n".encode())
            print(f"servo arm")
        else:
            self.toggle_btn.setText("Disarmed")
            arduino.write(f"servo disarm\n".encode())
            print(f"servo disarm")
    
    def closeEvent(self, event):
        if arduino.is_open:
            if mode == 2: #disarm servo 1st
                arduino.write(f"servo disarm\n".encode())
                print(f"servo disarm")
            arduino.close()
        print("Serial ports released.")
        print("Goodbye.")
        event.accept()

app = QApplication(sys.argv)
window = LEDControl()
window.show()
sys.exit(app.exec_())
