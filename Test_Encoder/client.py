import requests

ESP32_IP = "192.168.1.50"  # cambia con l'IP del tuo ESP32

url = f"http://{ESP32_IP}/add"

params = {
    "a": 10,
    "b": 25
}

response = requests.get(url, params=params)

print("Status:", response.status_code)
print("Risposta ESP32:", response.text)