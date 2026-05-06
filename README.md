def run_ai_model():
    import requests
    import time
    import pandas as pd
    import warnings
    from sklearn.linear_model import LinearRegression
    # -----------------------------
    # ThingSpeak Configuration
    # -----------------------------
    
    CHANNEL_ID = "3289190"
    READ_API_KEY = "HYNDJKQ8M7DHH1IV"
    WRITE_API_KEY = "8KFMKWGLWBIWT1IF"
    
    read_url = f"https://api.thingspeak.com/channels/{CHANNEL_ID}/feeds.csv?api_key={READ_API_KEY}"
    
    # -----------------------------
    # Read Data from ThingSpeak
    # -----------------------------
    
    data = pd.read_csv(read_url)
    
    data = data.rename(columns={
        "field1": "voltage",
        "field2": "current",
        "field3": "power"
    })
    
    data = data.dropna(subset=["voltage","current","power"])

# -----------------------------
# Train AI Model (Power Demand)
# -----------------------------

    # your AI code here
    X = data[["voltage","current"]]
    y = data["power"]

    model_power = LinearRegression()
    model_power.fit(X,y)

    # Latest measurement
    latest_voltage = data["voltage"].iloc[-1]
    latest_current = data["current"].iloc[-1]

    predicted_power = model_power.predict([[latest_voltage,latest_current]])[0]
    predicted_power = abs(predicted_power)
# -----------------------------
# Backup Time Prediction
# -----------------------------

# Example battery capacity (Ah)
    battery_capacity = 7.5   # change according to your battery

    battery_voltage_nominal = 12

# Estimate SOC from voltage
    soc = (latest_voltage - 11.5) / (12.7 - 11.5)

    remaining_energy = battery_capacity * battery_voltage_nominal * soc

    backup_time = remaining_energy / predicted_power
    backup_time = abs(backup_time)

# -----------------------------
# Write Predictions to ThingSpeak
# -----------------------------

    write_url = "https://api.thingspeak.com/update"

    payload = {
        "api_key": WRITE_API_KEY,
        "field7": predicted_power,
        "field8": backup_time
    }

    response = requests.post(write_url, data=payload)

    print("Predicted Power:", predicted_power)
    print("Predicted Backup Time:", backup_time, "hours")
    #print("ThingSpeak Update Response:", response.text)

    warnings.filterwarnings("ignore")

while True:
        run_ai_model()
        time.sleep(20)
>>>import time
>>>import time
>>>import sys
>>>!{sys.executable} -m pip install requests pandas scikit-learn
>>>the above code is to be run in the python kernel
