import pandas as pd
import matplotlib.pyplot as plt
import numpy as np
import os
import math

# Configuración
CSV_FILE = "rawData.csv"

def calculate_heading(mx, my, mz, offset=None, softiron=None):
    """
    Calcula el heading (dirección) a partir de los datos del magnetómetro
    """
    # Aplicar calibración si se proporciona
    if offset is not None and softiron is not None:
        mx_cal = (mx - offset[0]) * softiron[0]
        my_cal = (my - offset[1]) * softiron[1]
        mz_cal = (mz - offset[2]) * softiron[2]
    else:
        mx_cal = mx
        my_cal = my
        mz_cal = mz
    
    # Calcular heading en radianes
    heading_rad = np.arctan2(my_cal, mx_cal)
    
    # Convertir a grados y normalizar a 0-360
    heading_deg = np.degrees(heading_rad)
    heading_deg = (heading_deg + 360) % 360
    
    return heading_deg


def plot_heading_vs_time():
    """
    Calcula y muestra el heading en función del tiempo
    """
    if not os.path.exists(CSV_FILE):
        print(f"Error: No se encontró el archivo {CSV_FILE}")
        return
    
    try:
        # Leer datos
        data = pd.read_csv(CSV_FILE)
        mx = data['mx'].values
        my = data['my'].values
        mz = data['mz'].values
        
        # Calcular calibración
        offset = (np.max([mx, my, mz], axis=1) + np.min([mx, my, mz], axis=1)) / 2
        datos_corr = np.array([mx, my, mz]).T - offset
        escala = (np.max(datos_corr, axis=0) - np.min(datos_corr, axis=0)) / 2
        escala_ref = np.mean(escala)
        softiron = escala_ref / escala
        
        # Crear vector de tiempo (asumiendo 1ms entre muestras)
        time_vector = np.arange(len(mx)) * 0.001  # en segundos
        
        # Calcular headings
        heading_raw = calculate_heading(mx, my, mz)
        heading_calibrated = calculate_heading(mx, my, mz, offset, softiron)
        
        # Crear figura con subplots
        fig, axes = plt.subplots(3, 1, figsize=(12, 10))
        fig.suptitle('Análisis de Heading del Magnetómetro', fontsize=16)
        
        # Plot 1: Heading crudo vs tiempo
        axes[0].plot(time_vector, heading_raw, 'b-', alpha=0.7, linewidth=0.5)
        axes[0].set_ylabel('Heading Crudo (°)')
        axes[0].set_title('Heading sin Calibrar')
        axes[0].grid(True, alpha=0.3)
        axes[0].set_ylim(0, 360)
        
        # Plot 2: Heading calibrado vs tiempo
        axes[1].plot(time_vector, heading_calibrated, 'r-', alpha=0.7, linewidth=0.5)
        axes[1].set_ylabel('Heading Calibrado (°)')
        axes[1].set_title('Heading Calibrado')
        axes[1].grid(True, alpha=0.3)
        axes[1].set_ylim(0, 360)
        
        # Plot 3: Comparación
        axes[2].plot(time_vector, heading_raw, 'b-', alpha=0.5, linewidth=0.5, label='Crudo')
        axes[2].plot(time_vector, heading_calibrated, 'r-', alpha=0.7, linewidth=0.5, label='Calibrado')
        axes[2].set_xlabel('Tiempo (s)')
        axes[2].set_ylabel('Heading (°)')
        axes[2].set_title('Comparación Crudo vs Calibrado')
        axes[2].grid(True, alpha=0.3)
        axes[2].set_ylim(0, 360)
        axes[2].legend()
        
        plt.tight_layout()
        
        # Mostrar estadísticas
        print("\n--- ESTADÍSTICAS DE HEADING ---")
        print(f"Duración total: {time_vector[-1]:.2f} segundos")
        print(f"Número de muestras: {len(mx)}")
        print(f"Frecuencia de muestreo: {len(mx)/time_vector[-1]:.1f} Hz")
        print(f"\nHeading crudo:")
        print(f"  Rango: {heading_raw.min():.1f}° - {heading_raw.max():.1f}°")
        print(f"  Media: {heading_raw.mean():.1f}°")
        print(f"  Desviación estándar: {heading_raw.std():.1f}°")
        print(f"\nHeading calibrado:")
        print(f"  Rango: {heading_calibrated.min():.1f}° - {heading_calibrated.max():.1f}°")
        print(f"  Media: {heading_calibrated.mean():.1f}°")
        print(f"  Desviación estándar: {heading_calibrated.std():.1f}°")
        
        plt.show()
        
    except Exception as e:
        print(f"Error al procesar los datos de heading: {e}")


def plot_magnetometer_data():
    """
    Lee datos del magnetómetro desde rawData.csv y muestra los círculos
    de calibración en tres plots separados (XY, XZ, YZ)
    """
    
    # Verificar si el archivo existe
    if not os.path.exists(CSV_FILE):
        print(f"Error: No se encontró el archivo {CSV_FILE}")
        print("Ejecuta primero el script de calibración para generar los datos.")
        return
    
    try:
        # Leer datos del CSV
        data = pd.read_csv(CSV_FILE)
        
        # Verificar que tenemos las columnas correctas
        if not all(col in data.columns for col in ['mx', 'my', 'mz']):
            print("Error: El archivo CSV debe contener las columnas 'mx', 'my', 'mz'")
            return
        
        # Extraer datos
        mx = data['mx'].values
        my = data['my'].values
        mz = data['mz'].values
        
        print(f"Datos cargados: {len(mx)} muestras")
        print(f"Rango X: {mx.min():.2f} a {mx.max():.2f}")
        print(f"Rango Y: {my.min():.2f} a {my.max():.2f}")
        print(f"Rango Z: {mz.min():.2f} a {mz.max():.2f}")
        
        # Crear figura con 3 subplots
        fig, axes = plt.subplots(1, 3, figsize=(15, 5))
        fig.suptitle('Datos de Calibración del Magnetómetro', fontsize=16)
        
        # Plot 1: X vs Y
        axes[0].scatter(mx, my, alpha=0.6, s=1, c='blue')
        axes[0].set_xlabel('Magnetómetro X')
        axes[0].set_ylabel('Magnetómetro Y')
        axes[0].set_title('Plano XY')
        axes[0].grid(True, alpha=0.3)
        axes[0].set_aspect('equal', adjustable='box')
        
        # Plot 2: X vs Z
        axes[1].scatter(mx, mz, alpha=0.6, s=1, c='red')
        axes[1].set_xlabel('Magnetómetro X')
        axes[1].set_ylabel('Magnetómetro Z')
        axes[1].set_title('Plano XZ')
        axes[1].grid(True, alpha=0.3)
        axes[1].set_aspect('equal', adjustable='box')
        
        # Plot 3: Y vs Z
        axes[2].scatter(my, mz, alpha=0.6, s=1, c='green')
        axes[2].set_xlabel('Magnetómetro Y')
        axes[2].set_ylabel('Magnetómetro Z')
        axes[2].set_title('Plano YZ')
        axes[2].grid(True, alpha=0.3)
        axes[2].set_aspect('equal', adjustable='box')
        
        # Calcular y mostrar información de calibración
        offset = (np.max([mx, my, mz], axis=1) + np.min([mx, my, mz], axis=1)) / 2
        datos_corr = np.array([mx, my, mz]).T - offset
        escala = (np.max(datos_corr, axis=0) - np.min(datos_corr, axis=0)) / 2
        escala_ref = np.mean(escala)
        softiron = escala_ref / escala
        
        # Añadir centro calculado a cada plot
        axes[0].plot(offset[0], offset[1], 'ko', markersize=8, label=f'Centro ({offset[0]:.1f}, {offset[1]:.1f})')
        axes[1].plot(offset[0], offset[2], 'ko', markersize=8, label=f'Centro ({offset[0]:.1f}, {offset[2]:.1f})')
        axes[2].plot(offset[1], offset[2], 'ko', markersize=8, label=f'Centro ({offset[1]:.1f}, {offset[2]:.1f})')
        
        # Añadir leyendas
        for ax in axes:
            ax.legend()
        
        # Ajustar layout
        plt.tight_layout()
        
        # Mostrar información de calibración
        print("\n--- INFORMACIÓN DE CALIBRACIÓN ---")
        print(f"Hard-iron offset: [{offset[0]:.2f}, {offset[1]:.2f}, {offset[2]:.2f}]")
        print(f"Soft-iron scale:  [{softiron[0]:.3f}, {softiron[1]:.3f}, {softiron[2]:.3f}]")
        print(f"Escalas originales: [{escala[0]:.2f}, {escala[1]:.2f}, {escala[2]:.2f}]")
        
        # Mostrar los plots
        plt.show()
        
    except Exception as e:
        print(f"Error al procesar los datos: {e}")


def plot_calibrated_data():
    """
    Muestra los datos calibrados aplicando la corrección hard-iron y soft-iron
    """
    if not os.path.exists(CSV_FILE):
        print(f"Error: No se encontró el archivo {CSV_FILE}")
        return
    
    try:
        # Leer datos
        data = pd.read_csv(CSV_FILE)
        mx = data['mx'].values
        my = data['my'].values
        mz = data['mz'].values
        
        # Calcular calibración
        offset = (np.max([mx, my, mz], axis=1) + np.min([mx, my, mz], axis=1)) / 2
        datos_corr = np.array([mx, my, mz]).T - offset
        escala = (np.max(datos_corr, axis=0) - np.min(datos_corr, axis=0)) / 2
        escala_ref = np.mean(escala)
        softiron = escala_ref / escala
        
        # Aplicar calibración
        mx_cal = (mx - offset[0]) * softiron[0]
        my_cal = (my - offset[1]) * softiron[1]
        mz_cal = (mz - offset[2]) * softiron[2]
        
        # Crear figura comparativa
        fig, axes = plt.subplots(2, 3, figsize=(15, 10))
        fig.suptitle('Comparación: Datos Crudos vs Calibrados', fontsize=16)
        
        # Datos crudos
        axes[0,0].scatter(mx, my, alpha=0.6, s=1, c='blue')
        axes[0,0].set_title('Crudo XY')
        axes[0,0].set_xlabel('X')
        axes[0,0].set_ylabel('Y')
        axes[0,0].grid(True, alpha=0.3)
        axes[0,0].set_aspect('equal', adjustable='box')
        
        axes[0,1].scatter(mx, mz, alpha=0.6, s=1, c='red')
        axes[0,1].set_title('Crudo XZ')
        axes[0,1].set_xlabel('X')
        axes[0,1].set_ylabel('Z')
        axes[0,1].grid(True, alpha=0.3)
        axes[0,1].set_aspect('equal', adjustable='box')
        
        axes[0,2].scatter(my, mz, alpha=0.6, s=1, c='green')
        axes[0,2].set_title('Crudo YZ')
        axes[0,2].set_xlabel('Y')
        axes[0,2].set_ylabel('Z')
        axes[0,2].grid(True, alpha=0.3)
        axes[0,2].set_aspect('equal', adjustable='box')
        
        # Datos calibrados
        axes[1,0].scatter(mx_cal, my_cal, alpha=0.6, s=1, c='blue')
        axes[1,0].set_title('Calibrado XY')
        axes[1,0].set_xlabel('X')
        axes[1,0].set_ylabel('Y')
        axes[1,0].grid(True, alpha=0.3)
        axes[1,0].set_aspect('equal', adjustable='box')
        
        axes[1,1].scatter(mx_cal, mz_cal, alpha=0.6, s=1, c='red')
        axes[1,1].set_title('Calibrado XZ')
        axes[1,1].set_xlabel('X')
        axes[1,1].set_ylabel('Z')
        axes[1,1].grid(True, alpha=0.3)
        axes[1,1].set_aspect('equal', adjustable='box')
        
        axes[1,2].scatter(my_cal, mz_cal, alpha=0.6, s=1, c='green')
        axes[1,2].set_title('Calibrado YZ')
        axes[1,2].set_xlabel('Y')
        axes[1,2].set_ylabel('Z')
        axes[1,2].grid(True, alpha=0.3)
        axes[1,2].set_aspect('equal', adjustable='box')
        
        plt.tight_layout()
        plt.show()
        
    except Exception as e:
        print(f"Error al procesar los datos calibrados: {e}")


if __name__ == "__main__":
    print("=== VISUALIZACIÓN DE DATOS DEL MAGNETÓMETRO ===\n")
    
    # Mostrar menú
    print("Opciones:")
    print("1. Mostrar datos crudos")
    print("2. Mostrar comparación crudo vs calibrado")
    print("3. Mostrar heading vs tiempo")
    print("4. Mostrar todo")
    
    try:
        opcion = input("\nSelecciona una opción (1-4): ").strip()
        
        if opcion == "1":
            plot_magnetometer_data()
        elif opcion == "2":
            plot_calibrated_data()
        elif opcion == "3":
            plot_heading_vs_time()
        elif opcion == "4":
            plot_magnetometer_data()
            plot_calibrated_data()
            plot_heading_vs_time()
        else:
            print("Mostrando datos crudos por defecto...")
            plot_magnetometer_data()
            
    except KeyboardInterrupt:
        print("\nPrograma interrumpido por el usuario.")
    except Exception as e:
        print(f"Error: {e}")
        # Por defecto mostrar datos crudos
        plot_magnetometer_data()