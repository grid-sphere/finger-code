import serial
import time
import glob

# --- CONFIGURATION ---
COM_PORT = 'COM15'  # Change this to your ESP8266's COM port!
BAUD_RATE = 115200
# ---------------------

def upload_file(filename, sensor_id):
    # Read the hex text file and convert back to exactly 512 raw bytes
    bytes_list = []
    with open(filename, 'r') as f:
        for line in f:
            if line.startswith("0x"):
                parts = line.split(',')
                for p in parts:
                    p = p.strip()
                    if p.startswith("0x"):
                        bytes_list.append(int(p, 16))
                        
    if len(bytes_list) != 512:
        print(f"Error: {filename} does not contain exactly 512 bytes. Skipping.")
        return

    print(f"\n[SYSTEM] Restoring {filename} to Slot #{sensor_id}...")
    
    try:
        ser = serial.Serial(COM_PORT, BAUD_RATE, timeout=3)
        time.sleep(2) # Give ESP8266 a moment to reboot from serial connection
        
        # Flush old serial buffer data
        ser.reset_input_buffer()
        
        # Initiate transfer to the specific ID
        command = f"UPLOAD {sensor_id}\n"
        ser.write(command.encode('utf-8'))
        
        # Wait for the ESP8266 to signal READY
        ready = False
        start_wait = time.time()
        while time.time() - start_wait < 3:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            if line:
                print(f"ESP8266: {line}")
            if "READY" in line:
                ready = True
                break
                
        if not ready:
            print("Error: Did not receive READY signal from ESP8266.")
            return
            
        # Blast the 512 pure binary bytes over the wire
        ser.write(bytes(bytes_list))
        
        # Wait for the final confirmation log
        while True:
            line = ser.readline().decode('utf-8', errors='ignore').strip()
            if line:
                print(f"ESP8266: {line}")
            if "SUCCESS" in line or "FAILED" in line or "Error" in line:
                break
                
    except serial.SerialException:
        print(f"Error: Could not open {COM_PORT}. Make sure the Arduino Serial Monitor is CLOSED.")
    finally:
        if 'ser' in locals() and ser.is_open:
            ser.close()

if __name__ == '__main__':
    print("--- Automatic Fingerprint Restorer ---")
    
    # Automatically find all exported templates in the folder
    files = glob.glob("fingerprint_id_*.txt")
    
    if not files:
        print("No fingerprint files found in this folder.")
    else:
        for f in files:
            # Dynamically extract the target ID from the filename
            try:
                id_num = int(f.split("_id_")[1].split(".txt")[0])
                upload_file(f, id_num)
                time.sleep(2) # Brief pause between multiple file uploads
            except Exception as e:
                print(f"Failed to process {f}: {e}")