import requests

ESP32_IP = "192.168.137.186"  # cambia con l'IP del tuo ESP32

url = f"http://{ESP32_IP}/add"

url1 = f"http://{ESP32_IP}/getp"

params = {"a": 3465, "b": 3756}


print("Scrivi la potenza da dare al motore tra 0 e 1024")
pwm = int(input())
if pwm < 0: pwm = 0
if pwm > 1024: pwm = 1024


param1 = {"target": pwm}


response = requests.get(url1, params=param1)

print("Status:", response.status_code)
print("Risposta ESP32:", response.text)