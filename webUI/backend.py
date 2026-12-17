from flask import Flask, jsonify, render_template
import serial, time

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

title = "Web GUI LED controller interface\n\
Developed by : Dr Lee Yang Yang \n\
Last update : 8 Apr 2026 \n\
Description : This is a program to control ESP32 LED via the Internet. \n"

print(logo)
print(title)

from flask import Flask, jsonify, render_template
import serial, time

commands_blink = {
    0: "blink stop",
    1: "blink on"
}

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

# ===== Flask setup =====
app = Flask(__name__)

@app.route("/")
def home():
    return render_template("index.html")

@app.route('/led/<state>', methods=['GET', 'POST'])
def control_led(state):
    state = state.lower()

    if state == "on":
        arduino.write((commands_blink[1] + "\n").encode())
        return jsonify({"status": "ON sent"})

    elif state == "off":
        arduino.write((commands_blink[0] + "\n").encode())
        return jsonify({"status": "OFF sent"})

    else:
        return jsonify({"error": "Invalid state"}), 400

# ===== Main runner =====
if __name__ == '__main__':
    try:
        print("Web server running... Press Ctrl+C to stop")
        app.run(host='0.0.0.0', port=5000)

    except KeyboardInterrupt:
        print("\nKeyboardInterrupt received. Shutting down...")

    finally:
        # This ALWAYS runs (even on Ctrl+C)
        if arduino.is_open:
            arduino.close()
            print("Serial port closed")
