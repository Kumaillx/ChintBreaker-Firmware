import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox, filedialog
import paho.mqtt.client as mqtt
import threading
import time
import os
from datetime import datetime
import csv


class MQTTClientGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("PZEM MQTT Client")
        self.root.geometry("1000x700")

        # MQTT Configuration
        self.broker = "156.67.214.113"
        self.port = 1883
        self.client = None
        self.connected = False
        self.mac_address = ""

        # Data storage
        self.received_data = {}  # {date: {'buffer': '', 'lines': []}}
        self.config_data = ""
        self.aps_data = ""
        self.live_data_buffer = []

        # CSV Headers
        self.csv_header = "Time,ID,V1,I1,P1,PF1,THDV1,THDI1,V2,I2,P2,PF2,THDV2,THDI2,V3,I3,P3,PF3,THDV3,THDI3,F,TAP,EP,EN"

        self.setup_gui()

    def setup_gui(self):
        # ===== Connection Frame =====
        conn_frame = ttk.LabelFrame(self.root, text="Connection", padding=10)
        conn_frame.grid(row=0, column=0, columnspan=2, sticky="ew", padx=10, pady=5)

        ttk.Label(conn_frame, text="Broker:").grid(row=0, column=0, sticky="w")
        self.broker_entry = ttk.Entry(conn_frame, width=20)
        self.broker_entry.insert(0, self.broker)
        self.broker_entry.grid(row=0, column=1, padx=5)

        ttk.Label(conn_frame, text="Port:").grid(
            row=0, column=2, sticky="w", padx=(10, 0)
        )
        self.port_entry = ttk.Entry(conn_frame, width=10)
        self.port_entry.insert(0, str(self.port))
        self.port_entry.grid(row=0, column=3, padx=5)

        ttk.Label(conn_frame, text="Device MAC:").grid(
            row=0, column=4, sticky="w", padx=(10, 0)
        )
        self.mac_entry = ttk.Entry(conn_frame, width=20)
        self.mac_entry.insert(0, "004B1252AC64")
        self.mac_entry.grid(row=0, column=5, padx=5)

        self.connect_btn = ttk.Button(
            conn_frame, text="Connect", command=self.toggle_connection
        )
        self.connect_btn.grid(row=0, column=6, padx=10)

        self.status_label = ttk.Label(
            conn_frame, text="● Disconnected", foreground="red"
        )
        self.status_label.grid(row=0, column=7, padx=5)

        # ===== Notebook for different functions =====
        notebook = ttk.Notebook(self.root)
        notebook.grid(row=1, column=0, columnspan=2, sticky="nsew", padx=10, pady=5)

        # Configure grid weights
        self.root.grid_rowconfigure(1, weight=1)
        self.root.grid_columnconfigure(0, weight=1)

        # ===== Tab 1: Request Date Files =====
        date_frame = ttk.Frame(notebook, padding=10)
        notebook.add(date_frame, text="Request Date Files")

        ttk.Label(date_frame, text="Group (Slot):").grid(
            row=0, column=0, sticky="w", pady=5
        )
        self.group_var = tk.StringVar(value="1")
        group_combo = ttk.Combobox(
            date_frame,
            textvariable=self.group_var,
            values=["1", "2", "3"],
            width=10,
            state="readonly",
        )
        group_combo.grid(row=0, column=1, sticky="w", padx=5, pady=5)

        ttk.Label(date_frame, text="Dates (comma-separated):").grid(
            row=1, column=0, sticky="w", pady=5
        )
        ttk.Label(date_frame, text="Format: YYYYMMDD (e.g., 20260119,20260120)").grid(
            row=1, column=1, columnspan=2, sticky="w", padx=5
        )

        self.dates_entry = ttk.Entry(date_frame, width=50)
        self.dates_entry.grid(
            row=2, column=0, columnspan=3, sticky="ew", padx=5, pady=5
        )

        ttk.Button(
            date_frame, text="Request Files", command=self.request_date_files
        ).grid(row=3, column=0, pady=10)
        ttk.Button(
            date_frame, text="Save as CSV", command=self.save_date_files_as_csv
        ).grid(row=3, column=1, pady=10, padx=5)
        ttk.Button(date_frame, text="Clear Data", command=self.clear_date_data).grid(
            row=3, column=2, pady=10
        )

        # Data display
        ttk.Label(date_frame, text="Received Data:").grid(
            row=4, column=0, sticky="w", pady=(10, 5)
        )
        self.date_data_text = scrolledtext.ScrolledText(
            date_frame, height=20, width=100
        )
        self.date_data_text.grid(row=5, column=0, columnspan=3, sticky="nsew", pady=5)

        date_frame.grid_rowconfigure(5, weight=1)
        date_frame.grid_columnconfigure(0, weight=1)

        # ===== Tab 2: Config Management =====
        config_frame = ttk.Frame(notebook, padding=10)
        notebook.add(config_frame, text="Config Management")

        # Request Config
        ttk.Label(
            config_frame, text="Request Config File", font=("Arial", 10, "bold")
        ).grid(row=0, column=0, sticky="w", pady=(0, 10))

        ttk.Label(config_frame, text="Group (Slot):").grid(
            row=1, column=0, sticky="w", pady=5
        )
        self.config_group_var = tk.StringVar(value="1")
        config_group_combo = ttk.Combobox(
            config_frame,
            textvariable=self.config_group_var,
            values=["1", "2", "3"],
            width=10,
            state="readonly",
        )
        config_group_combo.grid(row=1, column=1, sticky="w", padx=5, pady=5)

        ttk.Button(
            config_frame, text="Request Config", command=self.request_config
        ).grid(row=2, column=0, pady=5)

        ttk.Separator(config_frame, orient="horizontal").grid(
            row=3, column=0, columnspan=3, sticky="ew", pady=20
        )

        # Set Config
        ttk.Label(
            config_frame,
            text="Set Config (Change Read Position)",
            font=("Arial", 10, "bold"),
        ).grid(row=4, column=0, sticky="w", pady=(0, 10))

        ttk.Label(config_frame, text="Group (Slot):").grid(
            row=5, column=0, sticky="w", pady=5
        )
        self.setconfig_group_var = tk.StringVar(value="1")
        setconfig_group_combo = ttk.Combobox(
            config_frame,
            textvariable=self.setconfig_group_var,
            values=["1", "2", "3"],
            width=10,
            state="readonly",
        )
        setconfig_group_combo.grid(row=5, column=1, sticky="w", padx=5, pady=5)

        ttk.Label(config_frame, text="Date (YYYYMMDD):").grid(
            row=6, column=0, sticky="w", pady=5
        )
        self.setconfig_date_entry = ttk.Entry(config_frame, width=20)
        self.setconfig_date_entry.grid(row=6, column=1, sticky="w", padx=5, pady=5)

        ttk.Button(config_frame, text="Set Config", command=self.set_config).grid(
            row=7, column=0, pady=10
        )

        # Config display
        ttk.Label(config_frame, text="Config Data:").grid(
            row=8, column=0, sticky="w", pady=(20, 5)
        )
        self.config_text = scrolledtext.ScrolledText(config_frame, height=15, width=80)
        self.config_text.grid(row=9, column=0, columnspan=3, sticky="nsew", pady=5)

        config_frame.grid_rowconfigure(9, weight=1)
        config_frame.grid_columnconfigure(0, weight=1)

        # ===== Tab 3: Device Management =====
        device_frame = ttk.Frame(notebook, padding=10)
        notebook.add(device_frame, text="Device Management")

        # Request APs
        ttk.Label(
            device_frame, text="WiFi Credentials (APs.txt)", font=("Arial", 10, "bold")
        ).grid(row=0, column=0, sticky="w", pady=(0, 10))
        ttk.Button(
            device_frame, text="Request APs File", command=self.request_aps
        ).grid(row=1, column=0, pady=5, sticky="w")

        self.aps_text = scrolledtext.ScrolledText(device_frame, height=8, width=80)
        self.aps_text.grid(row=2, column=0, columnspan=2, sticky="ew", pady=5)

        ttk.Separator(device_frame, orient="horizontal").grid(
            row=3, column=0, columnspan=2, sticky="ew", pady=20
        )

        # Set MQTT Server
        ttk.Label(
            device_frame, text="Change MQTT Server", font=("Arial", 10, "bold")
        ).grid(row=4, column=0, sticky="w", pady=(0, 10))
        ttk.Label(device_frame, text="New MQTT Server IP:").grid(
            row=5, column=0, sticky="w", pady=5
        )
        self.new_mqtt_server_entry = ttk.Entry(device_frame, width=30)
        self.new_mqtt_server_entry.insert(0, "156.67.214.113")
        self.new_mqtt_server_entry.grid(row=5, column=1, sticky="w", padx=5, pady=5)

        ttk.Button(
            device_frame, text="Set MQTT Server", command=self.set_mqtt_server
        ).grid(row=6, column=0, pady=10, sticky="w")

        ttk.Separator(device_frame, orient="horizontal").grid(
            row=7, column=0, columnspan=2, sticky="ew", pady=20
        )

        # Restart Device
        ttk.Label(device_frame, text="Device Control", font=("Arial", 10, "bold")).grid(
            row=8, column=0, sticky="w", pady=(0, 10)
        )
        ttk.Button(
            device_frame, text="Restart Device", command=self.restart_device
        ).grid(row=9, column=0, pady=5, sticky="w")

        # ===== Tab 4: Meter ID Management =====
        id_frame = ttk.Frame(notebook, padding=10)
        notebook.add(id_frame, text="Meter ID Management")

        # Set Meter ID
        ttk.Label(
            id_frame, text="Set Meter ID", font=("Arial", 10, "bold")
        ).grid(row=0, column=0, sticky="w", pady=(0, 10))

        ttk.Label(id_frame, text="Slot:").grid(row=1, column=0, sticky="w", pady=5)
        self.setid_slot_var = tk.StringVar(value="1")
        ttk.Combobox(
            id_frame,
            textvariable=self.setid_slot_var,
            values=["1", "2", "3"],
            width=10,
            state="readonly",
        ).grid(row=1, column=1, sticky="w", padx=5, pady=5)

        ttk.Label(id_frame, text="New Meter ID:").grid(row=2, column=0, sticky="w", pady=5)
        self.setid_entry = ttk.Entry(id_frame, width=40)
        self.setid_entry.grid(row=2, column=1, sticky="w", padx=5, pady=5)

        ttk.Button(id_frame, text="Set ID", command=self.set_meter_id).grid(
            row=3, column=0, pady=10, sticky="w"
        )

        ttk.Separator(id_frame, orient="horizontal").grid(
            row=4, column=0, columnspan=2, sticky="ew", pady=20
        )

        # Remove Meter ID
        ttk.Label(
            id_frame, text="Remove Meter ID", font=("Arial", 10, "bold")
        ).grid(row=5, column=0, sticky="w", pady=(0, 10))

        ttk.Label(id_frame, text="Slot:").grid(row=6, column=0, sticky="w", pady=5)
        self.removeid_slot_var = tk.StringVar(value="1")
        ttk.Combobox(
            id_frame,
            textvariable=self.removeid_slot_var,
            values=["1", "2", "3", "all"],
            width=10,
            state="readonly",
        ).grid(row=6, column=1, sticky="w", padx=5, pady=5)

        ttk.Button(id_frame, text="Remove ID", command=self.remove_meter_id).grid(
            row=7, column=0, pady=10, sticky="w"
        )

        # ===== Tab 5: Live Data Monitor =====
        live_frame = ttk.Frame(notebook, padding=10)
        notebook.add(live_frame, text="Live Data Monitor")

        # Meter ID input row
        meter_id_frame = ttk.Frame(live_frame)
        meter_id_frame.grid(row=0, column=0, sticky="ew", pady=5)

        ttk.Label(meter_id_frame, text="Meter ID:").grid(row=0, column=0, sticky="w")
        self.meter_id_entry = ttk.Entry(meter_id_frame, width=40)
        self.meter_id_entry.grid(row=0, column=1, padx=5, sticky="w")

        self.subscribe_live_btn = ttk.Button(
            meter_id_frame, text="Subscribe", command=self.subscribe_live_data
        )
        self.subscribe_live_btn.grid(row=0, column=2, padx=5)

        self.unsubscribe_live_btn = ttk.Button(
            meter_id_frame, text="Unsubscribe", command=self.unsubscribe_live_data
        )
        self.unsubscribe_live_btn.grid(row=0, column=3, padx=5)

        self.live_status_label = ttk.Label(meter_id_frame, text="Not subscribed", foreground="gray")
        self.live_status_label.grid(row=0, column=4, padx=10)

        self.live_data_text = scrolledtext.ScrolledText(
            live_frame, height=25, width=100
        )
        self.live_data_text.grid(row=1, column=0, sticky="nsew", pady=5)

        ttk.Button(
            live_frame,
            text="Clear Live Data",
            command=lambda: self.live_data_text.delete(1.0, tk.END),
        ).grid(row=2, column=0, pady=5)

        live_frame.grid_rowconfigure(1, weight=1)
        live_frame.grid_columnconfigure(0, weight=1)

        # ===== Tab 5: Logs =====
        logs_frame = ttk.Frame(notebook, padding=10)
        notebook.add(logs_frame, text="Logs")

        self.logs_text = scrolledtext.ScrolledText(logs_frame, height=30, width=100)
        self.logs_text.grid(row=0, column=0, sticky="nsew", pady=5)

        ttk.Button(
            logs_frame,
            text="Clear Logs",
            command=lambda: self.logs_text.delete(1.0, tk.END),
        ).grid(row=1, column=0, pady=5)

        logs_frame.grid_rowconfigure(0, weight=1)
        logs_frame.grid_columnconfigure(0, weight=1)

    def log(self, message):
        """Add message to logs tab"""
        timestamp = datetime.now().strftime("%H:%M:%S")
        log_msg = f"[{timestamp}] {message}\n"
        self.logs_text.insert(tk.END, log_msg)
        self.logs_text.see(tk.END)
        print(log_msg.strip())

    def toggle_connection(self):
        if self.connected:
            self.disconnect()
        else:
            self.connect()

    def connect(self):
        self.broker = self.broker_entry.get()
        self.port = int(self.port_entry.get())
        self.mac_address = self.mac_entry.get().strip().replace(":", "").lower()  # Convert to lowercase!

        if not self.mac_address:
            messagebox.showerror("Error", "Please enter a MAC address")
            return

        try:
            self.client = mqtt.Client()
            self.client.on_connect = self.on_connect
            self.client.on_message = self.on_message
            self.client.on_disconnect = self.on_disconnect

            self.log(f"Connecting to {self.broker}:{self.port}...")
            self.client.connect(self.broker, self.port, 60)
            self.client.loop_start()

        except Exception as e:
            self.log(f"Connection failed: {str(e)}")
            messagebox.showerror("Connection Error", str(e))

    def on_connect(self, client, userdata, flags, rc):
        if rc == 0:
            self.connected = True
            self.status_label.config(text="● Connected", foreground="green")
            self.connect_btn.config(text="Disconnect")
            self.log("Connected successfully!")

            # Subscribe to all relevant topics
            logs_topic = f"logs/{self.mac_address}"
            client.subscribe(logs_topic)
            self.log(f"Subscribed to: {logs_topic}")

            # Subscribe to push topics for all 3 groups
            for group in range(1, 4):
                push_topic = f"push/{self.mac_address}/slot{group}/+"
                client.subscribe(push_topic)
                self.log(f"Subscribed to: {push_topic}")

            # Subscribe to base push topics
            push_base = f"push/{self.mac_address}/+"
            client.subscribe(push_base)
            self.log(f"Subscribed to: {push_base}")

            self.log("Use Live Data Monitor tab to subscribe to a specific meter ID")

        else:
            self.log(f"Connection failed with code {rc}")
            messagebox.showerror("Connection Failed", f"Return code: {rc}")

    def on_message(self, client, userdata, msg):
        topic = msg.topic
        payload = msg.payload.decode("utf-8", errors="ignore")

        self.log(f"Received on {topic}: {payload[:100]}...")

        # Handle logs
        if topic == f"logs/{self.mac_address}":
            self.logs_text.insert(tk.END, f"[DEVICE] {payload}\n")
            self.logs_text.see(tk.END)
            return

        # Handle date file data (push/MAC/slotX/DATE)
        if topic.startswith(f"push/{self.mac_address}/slot"):
            parts = topic.split("/")
            if len(parts) >= 4:
                date_or_file = parts[3]

                # Check if it's a date file or config
                if date_or_file == "config":
                    self.config_data = payload
                    self.config_text.delete(1.0, tk.END)
                    self.config_text.insert(tk.END, payload)
                    self.log(f"Config file received for {parts[2]}")
                else:
                    # It's a date file - buffer the chunks and reconstruct complete lines
                    if date_or_file not in self.received_data:
                        self.received_data[date_or_file] = {"buffer": "", "lines": []}

                    # Add payload to buffer
                    self.received_data[date_or_file]["buffer"] += payload

                    # Extract complete lines
                    buffer = self.received_data[date_or_file]["buffer"]

                    self.log(
                        f"DEBUG [{date_or_file}]: Buffer size = {len(buffer)} bytes"
                    )

                    # Process complete records ending with >
                    processed_count = 0
                    while "<" in buffer and ">" in buffer:
                        # Find start and end markers
                        start_pos = buffer.index("<")
                        try:
                            end_pos = buffer.index(">", start_pos)
                        except ValueError:
                            break

                        # Extract the complete record
                        record = buffer[start_pos : end_pos + 1]
                        buffer = buffer[end_pos + 1 :]

                        # Clean the record
                        clean_record = record.strip()
                        if clean_record.startswith("<"):
                            clean_record = clean_record[1:]
                        if clean_record.endswith(">"):
                            clean_record = clean_record[:-1]
                        clean_record = clean_record.strip()

                        # Skip if it's the header line
                        if clean_record.startswith("Time,ID,"):
                            self.log(f"DEBUG [{date_or_file}]: Skipped header line")
                            continue

                        # Skip if too short
                        if len(clean_record) < 50:
                            self.log(
                                f"DEBUG [{date_or_file}]: Skipped short line ({len(clean_record)} chars)"
                            )
                            continue

                        # Count columns
                        num_cols = len(clean_record.split(","))

                        # Valid data row should have 24 columns
                        if num_cols == 24:
                            self.received_data[date_or_file]["lines"].append(
                                clean_record
                            )
                            self.date_data_text.insert(tk.END, f"{clean_record}\n")
                            self.date_data_text.see(tk.END)
                            processed_count += 1
                        else:
                            self.log(
                                f"DEBUG [{date_or_file}]: Skipped row with {num_cols} columns: {clean_record[:100]}..."
                            )

                    # Keep incomplete data in buffer
                    self.received_data[date_or_file]["buffer"] = buffer

                    line_count = len(self.received_data[date_or_file]["lines"])
                    self.log(
                        f"Date {date_or_file}: Processed {processed_count} lines this chunk, total {line_count} complete lines"
                    )

                    if len(buffer) > 0:
                        self.log(
                            f"DEBUG [{date_or_file}]: Remaining buffer = {len(buffer)} bytes"
                        )
            return

        # Handle APs file
        if topic == f"push/{self.mac_address}/APs":
            self.aps_data = payload
            self.aps_text.delete(1.0, tk.END)
            self.aps_text.insert(tk.END, payload)
            self.log("APs file received")
            return

        # Handle live data
        if topic.startswith("enfoTopic/"):
            self.live_data_text.insert(tk.END, f"{payload}\n")
            self.live_data_text.see(tk.END)
            return

    def on_disconnect(self, client, userdata, rc):
        self.connected = False
        self.status_label.config(text="● Disconnected", foreground="red")
        self.connect_btn.config(text="Connect")
        self.log("Disconnected from broker")

    def disconnect(self):
        if self.client:
            self.client.loop_stop()
            self.client.disconnect()

    def request_date_files(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        group = self.group_var.get()
        dates = self.dates_entry.get().strip()

        if not dates:
            messagebox.showwarning("No Dates", "Please enter at least one date")
            return

        topic = f"pull/{self.mac_address}/slot{group}"

        self.log(f"Requesting dates: {dates} from slot{group}")
        self.client.publish(topic, dates)

    def save_date_files_as_csv(self):
        if not self.received_data:
            messagebox.showwarning("No Data", "No data to save")
            return

        # Get the first date for filename
        first_key = sorted(self.received_data.keys())[0]
        first_date = first_key.split("_")[0] if "_" in first_key else first_key

        # Log what we have
        self.log("=" * 60)
        self.log("SAVE CSV DEBUG:")
        for key in sorted(self.received_data.keys()):
            if isinstance(self.received_data[key], dict):
                line_count = len(self.received_data[key].get("lines", []))
                buffer_size = len(self.received_data[key].get("buffer", ""))
                self.log(f"  {key}: {line_count} lines, buffer {buffer_size} bytes")
        self.log("=" * 60)

        filename = filedialog.asksaveasfilename(
            defaultextension=".csv",
            filetypes=[("CSV files", "*.csv"), ("All files", "*.*")],
            initialfile=f"{first_date}.csv",
        )

        if not filename:
            return

        try:
            with open(filename, "w", newline="", encoding="utf-8") as csvfile:
                writer = csv.writer(csvfile)

                # Write header
                writer.writerow(self.csv_header.split(","))

                # Combine all data from all variants
                all_lines = []
                for key in sorted(self.received_data.keys()):
                    if (
                        isinstance(self.received_data[key], dict)
                        and "lines" in self.received_data[key]
                    ):
                        lines_from_this_file = self.received_data[key]["lines"]
                        all_lines.extend(lines_from_this_file)
                        self.log(
                            f"  Added {len(lines_from_this_file)} lines from {key}"
                        )

                self.log(f"Total lines to write: {len(all_lines)}")

                rows_written = 0
                rows_skipped = 0

                # Write all lines
                for line in all_lines:
                    row = [field.strip() for field in line.split(",")]

                    if len(row) == 24:
                        writer.writerow(row)
                        rows_written += 1
                    else:
                        self.log(
                            f"Warning: Skipping malformed row with {len(row)} columns"
                        )
                        rows_skipped += 1

            self.log(
                f"CSV saved: {rows_written} rows written, {rows_skipped} rows skipped"
            )
            self.log(f"File location: {filename}")
            messagebox.showinfo("Success", f"Saved {rows_written} rows to:\n{filename}")

        except Exception as e:
            self.log(f"Error saving CSV: {str(e)}")
            messagebox.showerror("Error", f"Failed to save file:\n{str(e)}")

    def clear_date_data(self):
        self.received_data = {}
        self.date_data_text.delete(1.0, tk.END)
        self.log("Date data cleared")

    def request_config(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        group = self.config_group_var.get()
        topic = f"pull/{self.mac_address}/slot{group}"

        self.log(f"Requesting config from slot{group}")
        self.client.publish(topic, "/config")

    def set_config(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        group = self.setconfig_group_var.get()
        date = self.setconfig_date_entry.get().strip()

        if not date or len(date) != 8:
            messagebox.showwarning(
                "Invalid Date", "Please enter a valid date (YYYYMMDD)"
            )
            return

        topic = f"pull/{self.mac_address}/slot{group}"
        payload = f"/setconfig/slot{group}/{date}.txt"

        self.log(f"Setting config for slot{group} to date {date}")
        self.client.publish(topic, payload)

    def request_aps(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        topic = f"pull/{self.mac_address}"

        self.log("Requesting APs file")
        self.client.publish(topic, "/APs")

    def set_mqtt_server(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        new_server = self.new_mqtt_server_entry.get().strip()

        if not new_server:
            messagebox.showwarning("Invalid IP", "Please enter a valid IP address")
            return

        if not messagebox.askyesno(
            "Confirm",
            f"Change device MQTT server to {new_server}:1883?\n\nDevice will restart after this change.",
        ):
            return

        topic = f"pull/{self.mac_address}"
        payload = f"/setserver/{new_server}"

        self.log(f"Setting MQTT server to {new_server}")
        self.client.publish(topic, payload)

    def set_meter_id(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        slot = self.setid_slot_var.get()
        new_id = self.setid_entry.get().strip()

        if not new_id:
            messagebox.showwarning("No ID", "Please enter a Meter ID")
            return

        if not messagebox.askyesno(
            "Confirm",
            f"Set Slot {slot} Meter ID to:\n{new_id}\n\nDevice will restart after this change.",
        ):
            return

        topic = f"pull/{self.mac_address}/slot{slot}"
        payload = f"/setid/slot{slot}/{new_id}"

        self.log(f"Setting Slot {slot} ID to: {new_id}")
        self.client.publish(topic, payload)

    def remove_meter_id(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        slot = self.removeid_slot_var.get()

        if slot == "all":
            confirm_msg = "Remove ALL meter IDs?\n\nDevice will restart after this change."
        else:
            confirm_msg = f"Remove Slot {slot} Meter ID?\n\nDevice will restart after this change."

        if not messagebox.askyesno("Confirm", confirm_msg):
            return

        if slot == "all":
            topic = f"pull/{self.mac_address}/slot1"
            payload = "/removeid/all"
        else:
            topic = f"pull/{self.mac_address}/slot{slot}"
            payload = f"/removeid/slot{slot}"

        self.log(f"Removing meter ID: {slot}")
        self.client.publish(topic, payload)

    def restart_device(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        if not messagebox.askyesno("Confirm", "Restart the device?"):
            return

        topic = f"restart/{self.mac_address}"

        self.log("Sending restart command")
        self.client.publish(topic, "restart")

    def subscribe_live_data(self):
        if not self.connected:
            messagebox.showwarning("Not Connected", "Please connect first")
            return

        meter_id = self.meter_id_entry.get().strip()
        if not meter_id:
            messagebox.showwarning("No Meter ID", "Please enter a Meter ID")
            return

        # Unsubscribe from previous topic if any
        if hasattr(self, 'current_live_topic') and self.current_live_topic:
            self.client.unsubscribe(self.current_live_topic)
            self.log(f"Unsubscribed from: {self.current_live_topic}")

        self.current_live_topic = f"enfoTopic/{meter_id}"
        self.client.subscribe(self.current_live_topic)
        self.live_status_label.config(text=f"Listening: {meter_id}", foreground="green")
        self.log(f"Subscribed to: {self.current_live_topic}")

    def unsubscribe_live_data(self):
        if not self.connected:
            return

        if hasattr(self, 'current_live_topic') and self.current_live_topic:
            self.client.unsubscribe(self.current_live_topic)
            self.log(f"Unsubscribed from: {self.current_live_topic}")
            self.current_live_topic = None
            self.live_status_label.config(text="Not subscribed", foreground="gray")

    def on_closing(self):
        if self.connected:
            self.disconnect()
        self.root.destroy()


if __name__ == "__main__":
    root = tk.Tk()
    app = MQTTClientGUI(root)
    root.protocol("WM_DELETE_WINDOW", app.on_closing)
    root.mainloop()