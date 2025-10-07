import serial
import numpy as np
import csv
import time
import threading
from collections import deque
import matplotlib.pyplot as plt

# ---------- SERIAL CONFIG ----------
PORT = "/dev/cu.usbserial-110"
BAUD = 115200
CSV_FILE = "rawData.csv"
TIMEOUT = 2.0  # longer timeout for slow movements
BUFFER_SIZE = 10000  # data buffer

# ---------- FUNCTIONS ----------
def read_data(serial_port):
    """
    Reads CSV data (mx,my,mz) until 'END' or user interruption.
    Uses threading to avoid data loss at high frequency.
    """
    data = []
    line_buffer = deque()
    reading_active = True
    end_received = False
    
    def read_serial():
        """Thread for continuous serial port reading"""
        nonlocal reading_active
        temp_buffer = ""
        
        while reading_active:
            try:
                if serial_port.in_waiting > 0:
                    chunk = serial_port.read(serial_port.in_waiting).decode("utf-8", errors="ignore")
                    temp_buffer += chunk
                    
                    while '\n' in temp_buffer:
                        line, temp_buffer = temp_buffer.split('\n', 1)
                        line_buffer.append(line.strip())
                else:
                    time.sleep(0.001)  # very short pause to avoid CPU saturation
            except Exception as e:
                print(f"Serial reading error: {e}")
                break
    
    # Start reading thread
    reading_thread = threading.Thread(target=read_serial, daemon=True)
    reading_thread.start()
    
    try:
        print("Reading data... Press Ctrl+C to stop")
        counter = 0
        
        while reading_active and not end_received:
            # Process lines from buffer
            while line_buffer and not end_received:
                line = line_buffer.popleft()
                
                if line == "END":
                    end_received = True
                    reading_active = False
                    print(f"\nReceived 'END'. Total samples: {len(data)}")
                    break
                
                try:
                    mx, my, mz = map(float, line.split(","))
                    data.append([mx, my, mz])
                    counter += 1
                    
                    # Show progress every 1000 samples
                    if counter % 1000 == 0:
                        print(f"Samples received: {counter}")
                        
                except ValueError:
                    pass  # ignore corrupted lines
            
            # Check if thread is still active and we haven't received END
            if not reading_thread.is_alive() and not line_buffer and not end_received:
                print("Serial reading thread ended without receiving 'END'")
                break
                
            if not end_received:
                time.sleep(0.01)  # pause to allow buffer accumulation
            
    except KeyboardInterrupt:
        print(f"\nReading interrupted by user. Samples: {len(data)}")
        reading_active = False
    
    # Ensure thread stops
    reading_active = False
    return np.array(data)


def apply_calibration(data, offset, softiron):
    """
    Applies calibration corrections to magnetometer data
    """
    return (data - offset) * softiron


def calculate_heading(mx, my, mz, offset=None, softiron=None):
    """
    Calculates heading (direction) from magnetometer data
    """
    # Apply calibration if provided
    if offset is not None and softiron is not None:
        mx_cal = (mx - offset[0]) * softiron[0]
        my_cal = (my - offset[1]) * softiron[1]
        mz_cal = (mz - offset[2]) * softiron[2]
    else:
        mx_cal = mx
        my_cal = my
        mz_cal = mz
    
    # Calculate heading in radians
    heading_rad = np.arctan2(my_cal, mx_cal)
    
    # Convert to degrees and normalize to 0-360
    heading_deg = np.degrees(heading_rad)
    heading_deg = (heading_deg + 360) % 360
    
    return heading_deg


def plot_calibration_comparison(data_raw, data_cal1, data_cal2, offset1, softiron1, offset2, softiron2):
    """
    Plots comparison between raw, first calibration, and final calibration
    """
    if len(data_raw) == 0:
        print("No data to plot")
        return
    
    # Create figure with 3x3 subplots
    fig, axes = plt.subplots(3, 3, figsize=(18, 15))
    fig.suptitle('Magnetometer Calibration Progression', fontsize=16)
    
    datasets = [
        (data_raw, "Raw Data", "blue"),
        (data_cal1, "First Calibration", "orange"), 
        (data_cal2, "Final Calibration", "green")
    ]
    
    for row, (data, title, color) in enumerate(datasets):
        mx = data[:, 0]
        my = data[:, 1] 
        mz = data[:, 2]
        
        # XY plane
        axes[row, 0].scatter(mx, my, alpha=0.6, s=1, c=color)
        axes[row, 0].set_xlabel('Magnetometer X')
        axes[row, 0].set_ylabel('Magnetometer Y')
        axes[row, 0].set_title(f'{title} - XY Plane')
        axes[row, 0].grid(True, alpha=0.3)
        axes[row, 0].set_aspect('equal', adjustable='box')
        
        # XZ plane
        axes[row, 1].scatter(mx, mz, alpha=0.6, s=1, c=color)
        axes[row, 1].set_xlabel('Magnetometer X')
        axes[row, 1].set_ylabel('Magnetometer Z')
        axes[row, 1].set_title(f'{title} - XZ Plane')
        axes[row, 1].grid(True, alpha=0.3)
        axes[row, 1].set_aspect('equal', adjustable='box')
        
        # YZ plane
        axes[row, 2].scatter(my, mz, alpha=0.6, s=1, c=color)
        axes[row, 2].set_xlabel('Magnetometer Y')
        axes[row, 2].set_ylabel('Magnetometer Z')
        axes[row, 2].set_title(f'{title} - YZ Plane')
        axes[row, 2].grid(True, alpha=0.3)
        axes[row, 2].set_aspect('equal', adjustable='box')
        
        # Add center points
        if row > 0:  # For calibrated data
            offset = offset1 if row == 1 else offset2
            axes[row, 0].plot(0, 0, 'ko', markersize=8, label='Center (0,0)')
            axes[row, 1].plot(0, 0, 'ko', markersize=8, label='Center (0,0)')
            axes[row, 2].plot(0, 0, 'ko', markersize=8, label='Center (0,0)')
            
            for ax in axes[row]:
                ax.legend()
    
    plt.tight_layout()
    plt.show()


def plot_heading_comparison(data_raw, offset1, softiron1, offset2, softiron2):
    """
    Plots heading comparison between raw, first calibration, and final calibration
    """
    # Calculate headings
    heading_raw = calculate_heading(data_raw[:, 0], data_raw[:, 1], data_raw[:, 2])
    heading_cal1 = calculate_heading(data_raw[:, 0], data_raw[:, 1], data_raw[:, 2], offset1, softiron1)
    heading_cal2 = calculate_heading(data_raw[:, 0], data_raw[:, 1], data_raw[:, 2], offset2, softiron2)
    
    # Create time vector
    time_vector = np.arange(len(data_raw)) * 0.001  # assuming 1ms between samples
    
    # Create figure
    fig, axes = plt.subplots(4, 1, figsize=(15, 12))
    fig.suptitle('Heading Comparison: Raw vs Calibrated', fontsize=16)
    
    # Plot 1: Raw heading
    axes[0].plot(time_vector, heading_raw, 'b-', alpha=0.7, linewidth=0.5)
    axes[0].set_ylabel('Heading Raw (°)')
    axes[0].set_title('Raw Heading')
    axes[0].grid(True, alpha=0.3)
    axes[0].set_ylim(0, 360)
    
    # Plot 2: First calibration
    axes[1].plot(time_vector, heading_cal1, 'orange', alpha=0.7, linewidth=0.5)
    axes[1].set_ylabel('Heading Cal1 (°)')
    axes[1].set_title('First Calibration Heading')
    axes[1].grid(True, alpha=0.3)
    axes[1].set_ylim(0, 360)
    
    # Plot 3: Final calibration
    axes[2].plot(time_vector, heading_cal2, 'g-', alpha=0.7, linewidth=0.5)
    axes[2].set_ylabel('Heading Cal2 (°)')
    axes[2].set_title('Final Calibration Heading')
    axes[2].grid(True, alpha=0.3)
    axes[2].set_ylim(0, 360)
    
    # Plot 4: Comparison
    axes[3].plot(time_vector, heading_raw, 'b-', alpha=0.5, linewidth=0.5, label='Raw')
    axes[3].plot(time_vector, heading_cal1, 'orange', alpha=0.7, linewidth=0.5, label='First Cal')
    axes[3].plot(time_vector, heading_cal2, 'g-', alpha=0.7, linewidth=0.5, label='Final Cal')
    axes[3].set_xlabel('Time (s)')
    axes[3].set_ylabel('Heading (°)')
    axes[3].set_title('Heading Comparison')
    axes[3].grid(True, alpha=0.3)
    axes[3].set_ylim(0, 360)
    axes[3].legend()
    
    plt.tight_layout()
    
    # Print statistics
    print("\n--- HEADING STATISTICS ---")
    print(f"Raw heading - Range: {heading_raw.min():.1f}° to {heading_raw.max():.1f}°, Std: {heading_raw.std():.1f}°")
    print(f"First cal   - Range: {heading_cal1.min():.1f}° to {heading_cal1.max():.1f}°, Std: {heading_cal1.std():.1f}°")
    print(f"Final cal   - Range: {heading_cal2.min():.1f}° to {heading_cal2.max():.1f}°, Std: {heading_cal2.std():.1f}°")
    
    plt.show()


def calibration(data):
    """
    Calculates hard-iron and soft-iron using bounding box
    """
    offset = (np.max(data, axis=0) + np.min(data, axis=0)) / 2
    corrected_data = data - offset
    scale = (np.max(corrected_data, axis=0) - np.min(corrected_data, axis=0)) / 2
    reference_scale = np.mean(scale)
    softiron = reference_scale / scale
    return offset, softiron


def save_csv(filename, data):
    """
    Saves data in CSV format
    """
    with open(filename, mode="w", newline="") as f:
        writer = csv.writer(f)
        writer.writerow(["mx", "my", "mz"])
        writer.writerows(data)

def mainVisualizer():
    """
    Real-time magnetometer visualization.
    Sends START command and continuously displays magnetometer circles and heading.
    """
    
    def read_data_continuous_local(serial_port, max_samples=500):
        """
        Reads CSV data continuously and returns when buffer is full or timeout.
        Used for real-time visualization.
        """
        data = []
        line_buffer = deque()
        reading_active = True
        end_received = False
        
        def read_serial():
            """Thread for continuous serial port reading"""
            nonlocal reading_active
            temp_buffer = ""
            
            while reading_active:
                try:
                    if serial_port.in_waiting > 0:
                        chunk = serial_port.read(serial_port.in_waiting).decode("utf-8", errors="ignore")
                        temp_buffer += chunk
                        
                        while '\n' in temp_buffer:
                            line, temp_buffer = temp_buffer.split('\n', 1)
                            if line.strip():  # Only add non-empty lines
                                line_buffer.append(line.strip())
                    else:
                        time.sleep(0.001)
                except Exception as e:
                    print(f"Serial reading error: {e}")
                    break
        
        # Start reading thread
        reading_thread = threading.Thread(target=read_serial, daemon=True)
        reading_thread.start()
        
        start_time = time.time()
        timeout_duration = 1.0  # 1 second timeout
        
        try:
            while reading_active and not end_received and len(data) < max_samples:
                # Check for timeout
                if time.time() - start_time > timeout_duration:
                    break
                    
                # Process lines from buffer
                while line_buffer and not end_received and len(data) < max_samples:
                    line = line_buffer.popleft()
                    
                    # Skip status messages
                    if "Starting continuous" in line or "magnetometer" in line:
                        continue
                        
                    if line == "END":
                        end_received = True
                        reading_active = False
                        break
                    
                    try:
                        mx, my, mz = map(float, line.split(","))
                        data.append([mx, my, mz])
                            
                    except ValueError:
                        pass  # ignore corrupted lines
                
                if len(data) >= max_samples:
                    break
                    
                time.sleep(0.01)  # Small pause to allow buffer accumulation
                
        except KeyboardInterrupt:
            reading_active = False
        
        # Ensure thread stops
        reading_active = False
        return np.array(data), end_received

    def plot_realtime_visualization_local(data, window_title="Real-time Magnetometer"):
        """
        Creates or updates real-time plots for magnetometer data
        """
        if len(data) == 0:
            return None, None
        
        mx = data[:, 0]
        my = data[:, 1]
        mz = data[:, 2]
        
        # Calculate heading
        heading = calculate_heading(mx, my, mz)
        latest_heading = heading[-1] if len(heading) > 0 else 0
        
        # Clear previous plots
        plt.clf()
        
        # Create subplots
        fig = plt.gcf()
        fig.set_size_inches(16, 10)
        fig.suptitle(f'{window_title} - Latest Heading: {latest_heading:.1f}°', fontsize=16)
        
        # Magnetometer circles (2x2 grid for mag data)
        ax1 = plt.subplot(2, 3, 1)
        ax1.scatter(mx, my, alpha=0.6, s=2, c='blue')
        ax1.set_xlabel('Magnetometer X')
        ax1.set_ylabel('Magnetometer Y')
        ax1.set_title('XY Plane')
        ax1.grid(True, alpha=0.3)
        ax1.set_aspect('equal', adjustable='box')
        
        ax2 = plt.subplot(2, 3, 2)
        ax2.scatter(mx, mz, alpha=0.6, s=2, c='red')
        ax2.set_xlabel('Magnetometer X')
        ax2.set_ylabel('Magnetometer Z')
        ax2.set_title('XZ Plane')
        ax2.grid(True, alpha=0.3)
        ax2.set_aspect('equal', adjustable='box')
        
        ax3 = plt.subplot(2, 3, 3)
        ax3.scatter(my, mz, alpha=0.6, s=2, c='green')
        ax3.set_xlabel('Magnetometer Y')
        ax3.set_ylabel('Magnetometer Z')
        ax3.set_title('YZ Plane')
        ax3.grid(True, alpha=0.3)
        ax3.set_aspect('equal', adjustable='box')
        
        # Heading over time
        time_vector = np.arange(len(heading)) * 0.001  # assuming 1ms between samples
        ax4 = plt.subplot(2, 3, (4, 6))  # Spans bottom row
        ax4.plot(time_vector, heading, 'purple', alpha=0.8, linewidth=1)
        ax4.set_xlabel('Time (s)')
        ax4.set_ylabel('Heading (°)')
        ax4.set_title(f'Heading vs Time (Current: {latest_heading:.1f}°)')
        ax4.grid(True, alpha=0.3)
        ax4.set_ylim(0, 360)
        
        # Add statistics
        stats_text = f'Samples: {len(data)}\n'
        stats_text += f'Range X: {mx.min():.1f} to {mx.max():.1f}\n'
        stats_text += f'Range Y: {my.min():.1f} to {my.max():.1f}\n'
        stats_text += f'Range Z: {mz.min():.1f} to {mz.max():.1f}\n'
        stats_text += f'Heading Std: {heading.std():.1f}°'
        
        plt.figtext(0.02, 0.02, stats_text, fontsize=10, 
                    bbox=dict(boxstyle="round,pad=0.3", facecolor="lightgray"))
        
        plt.tight_layout()
        return fig, latest_heading
    
    # Main visualization logic
    # Setup matplotlib for interactive mode
    plt.ion()
    fig = plt.figure(figsize=(16, 10))
    
    try:
        with serial.Serial(PORT, BAUD, timeout=TIMEOUT) as arduino:
            # Clear buffers
            arduino.reset_input_buffer()
            arduino.reset_output_buffer()
            
            # Wait for Arduino initialization
            print("Waiting for Arduino initialization...")
            time.sleep(5)
            
            # Send START command
            arduino.write(b"START\n")
            arduino.flush()
            print("START command sent. Beginning real-time visualization...")
            print("Press Ctrl+C to stop")
            
            # Visualization parameters
            max_samples_per_update = 200  # Reduced for better responsiveness
            total_data = []
            update_counter = 0
            
            try:
                while True:
                    # Read new data
                    new_data, end_received = read_data_continuous_local(arduino, max_samples_per_update)
                    
                    if len(new_data) > 0:
                        # Add to total data buffer
                        if len(total_data) == 0:
                            total_data = new_data.tolist()
                        else:
                            total_data.extend(new_data.tolist())
                        
                        # Keep only recent data (rolling window)
                        max_total_samples = 2000  # Reduced for better performance
                        if len(total_data) > max_total_samples:
                            total_data = total_data[-max_total_samples:]
                        
                        # Convert to numpy array for plotting
                        plot_data = np.array(total_data)
                        
                        # Update visualization every few iterations for better performance
                        update_counter += 1
                        if update_counter >= 3:  # Update every 3 data batches
                            update_counter = 0
                            
                            # Update visualization
                            fig_handle, current_heading = plot_realtime_visualization_local(
                                plot_data, 
                                f"Real-time Magnetometer ({len(total_data)} samples)"
                            )
                            
                            # Force display update
                            plt.draw()
                            plt.pause(0.001)  # Very small pause
                            
                            # Print progress
                            print(f"Samples: {len(total_data)}, Heading: {current_heading:.1f}°", end='\r')
                    
                    if end_received:
                        print("\nReceived END signal from Arduino")
                        break
                        
                    # Very small delay to prevent overwhelming
                    time.sleep(0.001)
                    
            except KeyboardInterrupt:
                print("\nVisualization stopped by user")
                
                # Send STOP command to Arduino
                try:
                    arduino.write(b"STOP\n")
                    arduino.flush()
                    print("STOP command sent to Arduino")
                    
                    # Wait for END response
                    timeout = time.time() + 2.0  # 2 second timeout
                    while time.time() < timeout:
                        if arduino.in_waiting > 0:
                            response = arduino.readline().decode().strip()
                            if response == "END":
                                print("Received END confirmation from Arduino")
                                break
                        time.sleep(0.1)
                        
                except Exception as e:
                    print(f"Error sending STOP command: {e}")
                
            except Exception as e:
                print(f"Error in visualization: {e}")
                
            finally:
                # Save final data
                if len(total_data) > 0:
                    save_csv("realtime_data.csv", total_data)
                    print(f"Final data saved to realtime_data.csv ({len(total_data)} samples)")
                
    except Exception as e:
        print(f"Error connecting to Arduino: {e}")
        
    finally:
        # Keep final plot open
        plt.ioff()
        print("Visualization complete. Close the plot window to exit.")
        plt.show()


def read_data_timed(serial_port, duration_seconds=60):
    """
    Reads CSV data (mx,my,mz) for a specified duration in seconds.
    Uses threading to avoid data loss at high frequency.
    """
    data = []
    line_buffer = deque()
    reading_active = True
    start_time = time.time()
    
    def read_serial():
        """Thread for continuous serial port reading"""
        nonlocal reading_active
        temp_buffer = ""
        
        while reading_active:
            try:
                if serial_port.in_waiting > 0:
                    chunk = serial_port.read(serial_port.in_waiting).decode("utf-8", errors="ignore")
                    temp_buffer += chunk
                    
                    while '\n' in temp_buffer:
                        line, temp_buffer = temp_buffer.split('\n', 1)
                        line_buffer.append(line.strip())
                else:
                    time.sleep(0.001)
            except Exception as e:
                print(f"Serial reading error: {e}")
                break
    
    # Start reading thread
    reading_thread = threading.Thread(target=read_serial, daemon=True)
    reading_thread.start()
    
    try:
        print(f"Reading data for {duration_seconds} seconds... Press Ctrl+C to stop")
        counter = 0
        
        while reading_active and (time.time() - start_time) < duration_seconds:
            # Process lines from buffer
            while line_buffer:
                line = line_buffer.popleft()
                
                try:
                    mx, my, mz = map(float, line.split(","))
                    data.append([mx, my, mz])
                    counter += 1
                    
                    # Show progress every 1000 samples
                    if counter % 1000 == 0:
                        elapsed = time.time() - start_time
                        remaining = duration_seconds - elapsed
                        print(f"Samples received: {counter}, Time remaining: {remaining:.1f}s")
                        
                except ValueError:
                    pass  # ignore corrupted lines
            
            time.sleep(0.01)
            
    except KeyboardInterrupt:
        print(f"\nReading interrupted by user. Samples: {len(data)}")
    
    # Stop reading
    reading_active = False
    return np.array(data)

def plot_magnetometer_circles(data):
    """
    Plots magnetometer data circles for XY, XZ, YZ axis combinations
    """
    if len(data) == 0:
        print("No data to plot")
        return
    
    mx = data[:, 0]
    my = data[:, 1]
    mz = data[:, 2]
    
    # Create figure with 3 subplots
    fig, axes = plt.subplots(1, 3, figsize=(15, 5))
    fig.suptitle('Magnetometer Data Circles', fontsize=16)
    
    # Plot 1: X vs Y
    axes[0].scatter(mx, my, alpha=0.6, s=1, c='blue')
    axes[0].set_xlabel('Magnetometer X')
    axes[0].set_ylabel('Magnetometer Y')
    axes[0].set_title('XY Plane')
    axes[0].grid(True, alpha=0.3)
    axes[0].set_aspect('equal', adjustable='box')
    
    # Plot 2: X vs Z
    axes[1].scatter(mx, mz, alpha=0.6, s=1, c='red')
    axes[1].set_xlabel('Magnetometer X')
    axes[1].set_ylabel('Magnetometer Z')
    axes[1].set_title('XZ Plane')
    axes[1].grid(True, alpha=0.3)
    axes[1].set_aspect('equal', adjustable='box')
    
    # Plot 3: Y vs Z
    axes[2].scatter(my, mz, alpha=0.6, s=1, c='green')
    axes[2].set_xlabel('Magnetometer Y')
    axes[2].set_ylabel('Magnetometer Z')
    axes[2].set_title('YZ Plane')
    axes[2].grid(True, alpha=0.3)
    axes[2].set_aspect('equal', adjustable='box')
    
    # Adjust layout and show
    plt.tight_layout()
    plt.show()

def mainCalibration():
    """
    Two-stage magnetometer calibration with refinement
    """
    with serial.Serial(PORT, BAUD, timeout=TIMEOUT) as arduino:
        # Clear buffers
        arduino.reset_input_buffer()
        arduino.reset_output_buffer()
        
        # Wait for Arduino initialization
        print("Waiting for Arduino initialization...")
        time.sleep(5)
        
        print("="*60)
        print("STAGE 1: INITIAL CALIBRATION (Coarse Estimation)")
        print("="*60)
        
        # 1. First calibration run
        arduino.write(b"GET_CALIBRATION\n")
        arduino.flush()
        print("Stage 1: Command sent. Waiting for Arduino data...")

        # Read first dataset
        data1_raw = read_data(arduino)
        num_samples1_raw = len(data1_raw)
        print(f"Stage 1: Received {num_samples1_raw} raw samples")

        if num_samples1_raw == 0:
            print("No data received in stage 1. Check Arduino and port.")
            return

        # Average samples in groups of 10
        group_size = 10
        n_complete_groups = len(data1_raw) // group_size
        if n_complete_groups == 0:
            data1 = np.array([np.mean(data1_raw, axis=0)])
        else:
            truncated_data = data1_raw[:n_complete_groups * group_size]
            reshaped_data = truncated_data.reshape(n_complete_groups, group_size, 3)
            data1 = np.mean(reshaped_data, axis=1)
        
        num_samples1 = len(data1)
        print(f"Stage 1: Averaged to {num_samples1} samples (groups of {group_size})")

        # Calculate first calibration
        offset1, softiron1 = calibration(data1)
        print(f"\nStage 1 Results:")
        print(f"Hard-iron offset: {offset1}")
        print(f"Soft-iron scale:  {softiron1}")
        
        # Save first dataset (both raw and averaged)
        save_csv("stage1_raw_data.csv", data1_raw)
        save_csv("stage1_averaged_data.csv", data1)
        print("Stage 1 raw data saved to stage1_raw_data.csv")
        print("Stage 1 averaged data saved to stage1_averaged_data.csv")
        
        # Wait between stages
        print("\nWaiting 3 seconds before stage 2...")
        time.sleep(3)
        
        print("\n" + "="*60)
        print("STAGE 2: REFINED CALIBRATION")
        print("="*60)
        
        # 2. Second calibration run with first corrections applied
        arduino.write(b"GET_CALIBRATION\n")
        arduino.flush()
        print("Stage 2: Command sent. Waiting for Arduino data...")

        # Read second dataset
        data2_raw_original = read_data(arduino)
        num_samples2_raw = len(data2_raw_original)
        print(f"Stage 2: Received {num_samples2_raw} raw samples")

        if num_samples2_raw == 0:
            print("No data received in stage 2. Check Arduino and port.")
            return
            
        # Average samples in groups of 10
        group_size = 10
        n_complete_groups = len(data2_raw_original) // group_size
        if n_complete_groups == 0:
            data2_raw = np.array([np.mean(data2_raw_original, axis=0)])
        else:
            truncated_data = data2_raw_original[:n_complete_groups * group_size]
            reshaped_data = truncated_data.reshape(n_complete_groups, group_size, 3)
            data2_raw = np.mean(reshaped_data, axis=1)
        
        num_samples2 = len(data2_raw)
        print(f"Stage 2: Averaged to {num_samples2} samples (groups of {group_size})")
            
        # Apply first calibration to second dataset
        data2_cal1 = apply_calibration(data2_raw, offset1, softiron1)
        
        # Calculate refined calibration on pre-corrected data
        offset2_raw, softiron2_raw = calibration(data2_cal1)
        
        # Combine calibrations for final correction
        # Final offset = original offset + refined offset scaled by first softiron
        offset_final = offset1 + offset2_raw / softiron1
        
        # Final softiron = product of both corrections
        softiron_final = softiron1 * softiron2_raw
        
        print(f"\nStage 2 Raw Results:")
        print(f"Raw offset correction: {offset2_raw}")
        print(f"Raw scale correction:  {softiron2_raw}")
        
        print(f"\n" + "="*60)
        print("FINAL CALIBRATION RESULTS")
        print("="*60)
        print(f"Final hard-iron offset: {offset_final}")
        print(f"Final soft-iron scale:  {softiron_final}")
        
        # Apply final calibration to all datasets for comparison
        data1_final = apply_calibration(data1, offset_final, softiron_final)
        data2_final = apply_calibration(data2_raw, offset_final, softiron_final)
        
        # Save all datasets
        save_csv("stage2_raw_data.csv", data2_raw_original)
        save_csv("stage2_averaged_data.csv", data2_raw)
        save_csv("final_calibrated_data.csv", data2_final)
        
        print("\nData files saved:")
        print("- stage1_raw_data.csv: First collection (raw)")
        print("- stage1_averaged_data.csv: First collection (averaged)")
        print("- stage2_raw_data.csv: Second collection (raw)")
        print("- stage2_averaged_data.csv: Second collection (averaged)")
        print("- final_calibrated_data.csv: Final calibrated data (averaged)")
        
        # Quality assessment
        print(f"\n" + "="*60)
        print("CALIBRATION QUALITY ASSESSMENT")
        print("="*60)
        
        # Calculate standard deviations of magnitudes
        mag1_raw = np.sqrt(np.sum(data1**2, axis=1))
        mag1_cal = np.sqrt(np.sum(data1_final**2, axis=1))
        mag2_raw = np.sqrt(np.sum(data2_raw**2, axis=1))
        mag2_cal = np.sqrt(np.sum(data2_final**2, axis=1))
        
        print(f"Stage 1 - Raw magnitude std:        {mag1_raw.std():.3f}")
        print(f"Stage 1 - Calibrated magnitude std: {mag1_cal.std():.3f}")
        print(f"Stage 2 - Raw magnitude std:        {mag2_raw.std():.3f}")
        print(f"Stage 2 - Calibrated magnitude std: {mag2_cal.std():.3f}")
        print(f"Improvement factor: {mag2_raw.std() / mag2_cal.std():.2f}x")
        
        # Create comparison plots
        print(f"\n" + "="*60)
        print("GENERATING VISUALIZATION")
        print("="*60)
        
        # Plot calibration progression using stage 2 data
        data2_cal1_applied = apply_calibration(data2_raw, offset1, softiron1)
        plot_calibration_comparison(data2_raw, data2_cal1_applied, data2_final, 
                                  offset1, softiron1, offset_final, softiron_final)
        
        # Plot heading comparison using stage 2 data
        plot_heading_comparison(data2_raw, offset1, softiron1, offset_final, softiron_final)
        
        # Final summary
        print(f"\n" + "="*60)
        print("CALIBRATION COMPLETE")
        print("="*60)
        print("Use these final values in your Arduino code:")
        print(f"MAG_CAL_OFFSET[3] = {{ {offset_final[0]:.6f}, {offset_final[1]:.6f}, {offset_final[2]:.6f} }};")
        print(f"MAG_CAL_SCALE[3]  = {{ {softiron_final[0]:.6f}, {softiron_final[1]:.6f}, {softiron_final[2]:.6f} }};")


if __name__ == "__main__":
    print("Select mode:")
    print("1. Two-stage calibration (main)")
    print("2. Real-time visualizer (mainVisualizer)")
    
    try:
        choice = input("Enter choice (1-2): ").strip()

        if choice == "1":
            mainCalibration()
        elif choice == "2":
            mainVisualizer()
        else:
            print("Invalid choice. Running two-stage calibration by default...")
            mainCalibration()
            
    except KeyboardInterrupt:
        print("\nProgram interrupted by user.")
    except Exception as e:
        print(f"Error: {e}")
        # Default to main function
        mainCalibration()
