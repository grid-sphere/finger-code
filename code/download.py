import serial
import time

# --- CONFIGURATION ---
COM_PORT = 'COM15'  # Update if it changes
BAUD_RATE = 115200
# ---------------------

try:
    print(f"Connecting to {COM_PORT}...")
    ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=0.1)
    time.sleep(2)
    print("Connected! Please wait for the sensor to boot...\n")
    
    current_file = None
    recording = False
    
    while True:
        # Read incoming lines from ESP8266
        line = ser.readline().decode('utf-8', errors='ignore').strip()
        
        if line:
            # Print everything the ESP8266 says to the console
            print(line)
            
            # If the ESP8266 asks for an ID, trigger Python input
            if "Please type the ID #" in line:
                user_id = input("\n>> ENTER ID NUMBER: ")
                # Send the ID back to the ESP8266
                ser.write((user_id + "\n").encode('utf-8'))
                
            # If the ESP8266 starts sending the file data, catch it
            elif line.startswith("=== TEMPLATE DATA FOR ID #"):
                id_str = line.split("#")[1].split(" ")[0]
                filename = f"fingerprint_id_{id_str}.txt"
                current_file = open(filename, "w")
                recording = True
                print(f"\n[SYSTEM] Creating local backup: {filename}")
                continue
                
            # Close the file when the data block finishes
            elif line.startswith("======") and recording:
                current_file.close()
                recording = False
                print(f"[SYSTEM] Backup successfully saved to {filename}!\n")
                continue
                
            # Write the raw hex data into the file
            if recording and line.startswith("0x"):
                current_file.write(line + "\n")
                
except serial.SerialException:
    print(f"Error: Could not open {COM_PORT}. Make sure the Arduino IDE Serial Monitor is CLOSED.")
except KeyboardInterrupt:
    print("\nExiting program.")
finally:
    if 'ser' in locals() and ser.is_open:
        ser.close()