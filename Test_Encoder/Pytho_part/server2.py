import socket
import struct
import threading
import time


def get_local_ip():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        s.connect(("8.8.8.8", 80))
        local_ip = s.getsockname()[0]
    except Exception:
        local_ip = "127.0.0.1"
    finally:
        s.close()
    return local_ip


PC_IP = get_local_ip()
UDP_PORT = 12340

print("=" * 50)
print(f"-> Inserisci questo IP nell'ESP32: {PC_IP}")
print(f"-> Porta configurata: {UDP_PORT}")
print("=" * 50)

UDP_IP = "0.0.0.0"
sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
sock.bind((UDP_IP, UDP_PORT))

print(f"Server UDP in ascolto su {UDP_IP}:{UDP_PORT}...\n")

STRUCT_FORMAT = "<fff"
EXPECTED_SIZE = struct.calcsize(STRUCT_FORMAT)


# --- THREAD DEL CRONOMETRO ---
def print_time_continuous():
    start_time = time.time()
    while True:
        elapsed = time.time() - start_time
        # Stampa il tempo trascorso ogni secondo
        print(f"\n[TIMER] ---> Tempo totale trascorso: {elapsed:.1f} secondi")
        time.sleep(1)  # Pausa di 1 secondo per non intasare il terminale


# Avvia il thread in modalità "daemon" (così si chiude da solo quando chiudi lo script)
timer_thread = threading.Thread(target=print_time_continuous, daemon=True)
timer_thread.start()
# -----------------------------

i = 0

# Il thread principale si blocca qui in attesa, ma il timer_thread continua a stampare
while True:
    data, addr = sock.recvfrom(1024)  # <--- PUNTO BLOCCANTE

    if len(data) == EXPECTED_SIZE:
        pp, pi, pt = struct.unpack(STRUCT_FORMAT, data)
        print(f"{i}:[{addr[0]}:{addr[1]}] pp: {pp:2f} | pi: {pi:2f} | pi: {pt:2f}")
    else:
        print(f"{i}:[{addr[0]}:{addr[1]}] Dati grezzi ricevuti ({len(data)} byte): {data}")

    i += 1