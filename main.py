
import cv2
import mediapipe as mp
import serial
import time
from collections import deque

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
Description : This is a program to control LED blinking via hand gesture over the camera.\n"

print(logo,author)

# ==========================================
# Arduino Serial Configuration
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
    if isESP == 'y' or 'Y':
        # Prevent ESP32 auto-reset when opening serial port
        arduino.setDTR(False)
        arduino.setRTS(False)

        print("Wait for ESP32 to complete reset...")
        time.sleep(2)
        print(f"Connected to ESP32 on {port}")
    else:
        time.sleep(2)  # Wait for Arduino reset
        print("Connected to Arduino:", port)
        
except Exception as e:
    print(f"Failed to open serial port: {e}")
    print("Exiting!")
    exit(1)

# ==========================================
# MediaPipe Initialization
# ==========================================
mp_hands = mp.solutions.hands
hands = mp_hands.Hands(
    max_num_hands=1,
    min_detection_confidence=0.7,
    min_tracking_confidence=0.7
)

mp_drawing = mp.solutions.drawing_utils

cap = cv2.VideoCapture(0)

# Avoid repeatedly sending the same command
last_command = ""
MCU_data = None


# ==========================================
# First-order IIR filter parameters
# ==========================================
iir_factor = 0.8
previous_index = -1
filtered = 0

# ==========================================
# Hand Gesture Recognition
# ==========================================
def count_fingers(hand):
    lm = hand.landmark

    fingers = 0

    # Thumb: compare horizontal position
    if lm[4].x < lm[3].x:
        fingers += 1

    # Other four fingers
    tips = [8, 12, 16, 20]
    pips = [6, 10, 14, 18]

    for tip, pip in zip(tips, pips):
        if lm[tip].y < lm[pip].y:
            fingers += 1

    return fingers

# ==========================================
# Noise filtering
# ==========================================
def iir_filter(new_index):

    global previous_index, filtered
    filtered = iir_factor * filtered + (1-iir_factor)*(new_index)

    # Accept only if the result is close to a new index
    if abs(filtered - new_index) < 0.25:
        previous_index = new_index

    return previous_index

# ==========================================
# Data extraction
# ==========================================
def read_tokens(ser):
    lines = deque(ser.read_all().decode(
        'utf-8', errors='ignore'
    ).splitlines(), maxlen=10)

    return [line[1:].strip() for line in lines
            if line.startswith('#')]

# ==========================================
# Arduino Command Mapping
# ==========================================
commands_blink = {
    -1: "blink stop",
    0: "blink on",
    1: "blink freq 1",
    2: "blink freq 2",
    3: "blink freq 5",
    4: "blink freq 10",
    5: "blink pHigh 20 pLow 500"
}
commands_servo = {
    -1: "servo disarm",
    0: "servo arm",
    1: "servo pulse 1050",
    2: "servo pulse 1100",
    3: "servo pulse 1200",
    4: "servo pulse 1400",
    5: "servo pulse 1800"
}

# ==========================================
# Main Loop
# ==========================================
try:
    while cap.isOpened():

        ret, frame = cap.read()

        if not ret:
            continue

        frame_rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        results = hands.process(frame_rgb)

        if results.multi_hand_landmarks:
            for hand_landmarks in results.multi_hand_landmarks:

                mp_drawing.draw_landmarks(
                    frame, hand_landmarks, mp_hands.HAND_CONNECTIONS
                )

                raw_fingers = count_fingers(hand_landmarks)
        else:
            raw_fingers = -1

        # with IIR filtering
        fingers = iir_filter(raw_fingers)
        if mode == 1:
            command = commands_blink[fingers]
        else:
            command = commands_servo[fingers]
        
        # no IIR filtering
        #fingers = raw_fingers
        #command = commands_blink[fingers]
        if command != last_command:
            arduino.write((command + "\n").encode())
            print("Gesture:", fingers, "->", command)
            last_command = command
            arduino.write(("temp\n").encode()) # get MCU temp
            for token in read_tokens(arduino):
                MCU_data = token
            
        cv2.putText(
            frame, f"Fingers: {fingers} | {command}",
            (10, 30), cv2.FONT_HERSHEY_SIMPLEX,
            0.8, (0, 255, 0), 2
        )
        cv2.putText(
            frame, f"{MCU_data}",
            (10, 60), cv2.FONT_HERSHEY_SIMPLEX,
            0.8, (0, 255, 0), 2
        )
        cv2.imshow('Hand Recognition', frame)
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break
        if cv2.getWindowProperty("Hand Recognition", cv2.WND_PROP_VISIBLE) < 1:
            break

except KeyboardInterrupt:
    print("\nKeyboard interrupt detected.")

finally:
    print("Cleaning up...")
    try:
        if arduino.is_open:
            arduino.write(b"stop\n")
            arduino.close()
    except Exception as e:
        print("Serial cleanup:", e)

    cap.release()
    hands.close()
    cv2.destroyAllWindows()

    print("Camera and serial ports released.")

