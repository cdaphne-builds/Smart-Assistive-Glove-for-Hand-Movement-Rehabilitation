#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <math.h>

const int MPU_ADDR = 0x68;

// ================================================================
// 1. ACADEMIC & PROJECT METADATA
// ================================================================
const String COLLEGE_NAME  = "EAST POINT COLLEGE OF ENGINEERING AND TECHNOLOGY";
const String STUDENT1_NAME = "NAME";
const String STUDENT1_USN  = "USN";

const String STUDENT2_NAME = "NAME";
const String STUDENT2_USN  = "USN";

const String GUIDE_NAME    = "GUIDE NAME";

// ================================================================
// 2. WI-FI & PIN DEFINITIONS
// ================================================================
const char*  YOUR_WIFI_NAME    = "YOUR_WIFI_NAME";
const char*  YOUR_WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const int PIN_PRESSURE_SENSOR = 34;   // Analog pin for pressure sensor / FSR (display only)
const int ADC_ZERO_OFFSET     = 150;  // Set to your resting ADC reading at 0 pressure
const int ADC_MAX_SCALE       = 3600; // Set to your ADC reading at max pressure

// L298N Driver Pins (Pump)
const int PIN_PUMP_ENA        = 25; // PWM Speed Pin (JUMPER REMOVED FROM ENA)
const int PIN_PUMP_IN1        = 26; // Dir Pin 1 (HIGH)
const int PIN_PUMP_IN2        = 27; // Dir Pin 2 (LOW)

// Relay Pin (Controls the 2 Solenoid Valves for Air IN / Air OUT)
const int PIN_RELAY           = 32; 

// Low frequency (1kHz) gives max torque for DC Air Pumps
const int PWM_FREQ = 1000; 
const int PWM_RES  = 8; // 8-bit resolution (0-255)

WebServer server(80);

// Global Telemetry Variables
float currentDevAngle  = 0.0;
int currentBendPct      = 0;
String currentState     = "STRAIGHT";
float currentPressure   = 0.0; 
float filteredPressure  = 0.0;

// Pneumatic Control Modes: "AUTO", "INFLATE", "DEFLATE", "HOLD"
String activePneumaticMode = "AUTO"; 
int userSelectedSpeed      = 100;  // Saved speed (20-100%) from slider
int pumpDutyCycle          = 0;    // Active pump speed 0 - 100%
bool isRelayActive         = false; // Relay state (true = Relay ON / Air OUT, false = Relay OFF / Air IN)

// Non-blocking Timing Variables
unsigned long lastSensorRead = 0;
const long SENSOR_INTERVAL   = 20; // 50Hz sensor read rate

unsigned long lastSerialLog  = 0;
const long SERIAL_INTERVAL   = 250; // 4Hz Serial diagnostic rate

unsigned long lastAutoToggle = 0;     // Timer for Auto Mode relay toggle
bool autoRelayState          = false; // Current toggle state for Auto Mode

// Calibrated Straight Reference
const float REF_X = -3000.0;
const float REF_Y =   750.0;
const float REF_Z = -16350.0;
const float MAG_REF = sqrt(REF_X * REF_X + REF_Y * REF_Y + REF_Z * REF_Z);

const float THRESHOLD_STRAIGHT_MAX = 50.0;  
const float THRESHOLD_HALF_MAX     = 125.0; 

// ================================================================
// 3. DASHBOARD UI WITH STACKED (NON-OVERLAPPING) CANVAS LAYOUT
// ================================================================
String getDashboardHTML() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 Realtime Pneumatic Rehab Glove</title>
    <style>
        * { box-sizing: border-box; }
        body { 
            margin: 0; 
            padding: 15px; 
            background: #090d16; 
            color: #f8fafc; 
            font-family: system-ui, sans-serif; 
            display: flex; 
            flex-direction: column; 
            align-items: center; 
            min-height: 100vh;
            overflow-y: auto;
        }
        
        .ui-card { 
            position: relative; 
            width: 100%; 
            max-width: 550px; 
            background: rgba(15, 23, 42, 0.94); 
            border: 1px solid #334155; 
            padding: 16px; 
            border-radius: 14px; 
            box-shadow: 0 10px 25px rgba(0,0,0,0.5); 
            margin-bottom: 15px;
        }

        h2 { margin: 0 0 2px 0; font-size: 15px; color: #38bdf8; text-transform: uppercase; letter-spacing: 1px; }
        .college-title { font-size: 11px; color: #94a3b8; font-weight: bold; border-bottom: 1px solid #334155; padding-bottom: 6px; margin-bottom: 8px; }
        
        .info-box { background: rgba(30, 41, 59, 0.6); padding: 6px 10px; border-radius: 8px; margin-bottom: 8px; border: 1px solid #334155; font-size: 11px; color: #cbd5e1; }
        .info-row { display: flex; justify-content: space-between; margin: 2px 0; }
        
        .stat-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; margin: 8px 0; }
        .stat-item { background: rgba(30, 41, 59, 0.4); padding: 6px 10px; border-radius: 6px; border: 1px solid #1e293b; display: flex; justify-content: space-between; align-items: center; font-size: 12px; }
        .stat-val { font-weight: bold; font-family: monospace; font-size: 13px; }
        
        .badge { padding: 3px 8px; border-radius: 10px; font-weight: bold; font-size: 11px; }
        .badge-STRAIGHT { background: #059669; color: #ecfdf5; }
        .badge-HALF-FOLDED { background: #d97706; color: #fffbeb; }
        .badge-FULL-FOLDED { background: #dc2626; color: #fef2f2; }
        
        .air-status { font-weight: bold; padding: 3px 8px; border-radius: 6px; font-size: 11px; }
        .air-pumping { background: #0284c7; color: #f0f9ff; }
        .air-releasing { background: #f43f5e; color: #fff1f2; }
        .air-holding { background: #475569; color: #f8fafc; }
        
        .btn-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; margin-top: 6px; }
        .mode-btn { background: #1e293b; color: #f8fafc; border: 1px solid #334155; padding: 8px; border-radius: 6px; font-weight: bold; cursor: pointer; font-size: 11px; text-align: center; }
        .mode-btn.active { border-color: #38bdf8; background: #0284c7; }
        .mode-btn-deflate.active { border-color: #f43f5e; background: #e11d48; }
        
        .slider-container { display: flex; align-items: center; gap: 8px; margin-top: 8px; }
        input[type=range] { flex: 1; height: 6px; border-radius: 5px; background: #334155; outline: none; cursor: pointer; accent-color: #38bdf8; }

        #canvas-container { 
            width: 100%; 
            max-width: 550px; 
            display: flex; 
            justify-content: center; 
            align-items: center; 
        }
        
        canvas { 
            width: 100%; 
            max-width: 550px;
            height: auto; 
            background: #111827; 
            border-radius: 16px; 
            box-shadow: 0 10px 40px rgba(0,0,0,0.8); 
            border: 1px solid #1e293b; 
        }
    </style>
</head>
<body>
    <div class="ui-card">
        <h2>Realtime Glove Control Panel</h2>
        <div class="college-title">)rawliteral" + COLLEGE_NAME + R"rawliteral(</div>

        <div class="info-box">
            <div class="info-row"><span>Student 1:</span><b>)rawliteral" + STUDENT1_NAME + " (" + STUDENT1_USN + ")" + R"rawliteral(</b></div>
            <div class="info-row"><span>Student 2:</span><b>)rawliteral" + STUDENT2_NAME + " (" + STUDENT2_USN + ")" + R"rawliteral(</b></div>
            <div class="info-row" style="margin-top: 2px; color: #38bdf8;"><span>Guide:</span><b>)rawliteral" + GUIDE_NAME + R"rawliteral(</b></div>
        </div>

        <div class="stat-grid">
            <div class="stat-item">
                <span>State:</span>
                <span id="state-badge" class="badge badge-STRAIGHT">STRAIGHT</span>
            </div>
            <div class="stat-item">
                <span>Bend:</span>
                <span class="stat-val" id="val-bend">0%</span>
            </div>
            <div class="stat-item">
                <span>Pressure:</span>
                <span class="stat-val" style="color: #f43f5e;" id="val-pressure">0.0 kPa</span>
            </div>
            <div class="stat-item">
                <span>Air:</span>
                <span id="air-status-tag" class="air-status air-holding">HOLDING</span>
            </div>
        </div>

        <div style="border-top: 1px solid #334155; padding-top: 6px;">
            <span style="font-weight: bold; color: #38bdf8; font-size: 11px;">PNEUMATIC COMMANDS</span>
            <div class="btn-grid">
                <button id="btn-auto" class="mode-btn active" onclick="setMode('AUTO')">AUTO FLEX</button>
                <button id="btn-hold" class="mode-btn" onclick="setMode('HOLD')">HOLD AIR</button>
                <button id="btn-inflate" class="mode-btn" onclick="setMode('INFLATE')">GIVE AIR (+)</button>
                <button id="btn-deflate" class="mode-btn mode-btn-deflate" onclick="setMode('DEFLATE')">RELEASE AIR (-)</button>
            </div>
            
            <div class="slider-container">
                <span style="font-size: 11px;">Motor Speed:</span>
                <input type="range" id="pumpSlider" min="20" max="100" value="100" oninput="document.getElementById('sliderVal').innerText = this.value + '%'; updateSpeedOnly()">
                <span id="sliderVal" class="stat-val" style="font-size: 11px;">100%</span>
            </div>
        </div>
    </div>

    <div id="canvas-container">
        <canvas id="handCanvas" width="550" height="500"></canvas>
    </div>

    <script>
        const canvas = document.getElementById('handCanvas');
        const ctx = canvas.getContext('2d');

        let currentMode = 'AUTO';
        let currentBend = 0;
        let targetBend = 0;
        let isFetching = false;

        async function setMode(mode) {
            currentMode = mode;
            const speed = document.getElementById('pumpSlider').value;
            
            document.querySelectorAll('.mode-btn').forEach(b => b.classList.remove('active'));
            if(mode === 'AUTO') document.getElementById('btn-auto').classList.add('active');
            if(mode === 'HOLD') document.getElementById('btn-hold').classList.add('active');
            if(mode === 'INFLATE') document.getElementById('btn-inflate').classList.add('active');
            if(mode === 'DEFLATE') document.getElementById('btn-deflate').classList.add('active');

            try {
                await fetch('/setAirMode?mode=' + mode + '&speed=' + speed);
            } catch(e) {}
        }

        async function updateSpeedOnly() {
            const speed = document.getElementById('pumpSlider').value;
            try {
                await fetch('/setAirMode?mode=' + currentMode + '&speed=' + speed);
            } catch(e) {}
        }

        function renderSkeletalHand(bendPct) {
            ctx.clearRect(0, 0, canvas.width, canvas.height);

            const centerX = canvas.width / 2;
            const centerY = canvas.height / 2 + 110;
            const bendRad = (bendPct / 100) * (Math.PI / 1.9);

            const wrist = { x: centerX, y: centerY + 30 };

            const mcpJoints = [
                { x: centerX - 65, y: centerY - 35, len: 45 },
                { x: centerX - 32, y: centerY - 65, len: 75 },
                { x: centerX,      y: centerY - 75, len: 85 },
                { x: centerX + 32, y: centerY - 65, len: 75 },
                { x: centerX + 60, y: centerY - 40, len: 55 }
            ];

            ctx.strokeStyle = '#334155';
            ctx.lineWidth = 3;
            mcpJoints.forEach(mcp => {
                ctx.beginPath();
                ctx.moveTo(wrist.x, wrist.y);
                ctx.lineTo(mcp.x, mcp.y);
                ctx.stroke();
            });

            ctx.fillStyle = '#38bdf8';
            ctx.beginPath();
            ctx.arc(wrist.x, wrist.y, 10, 0, Math.PI * 2);
            ctx.fill();

            mcpJoints.forEach((mcp) => {
                const len = mcp.len;

                const pipX = mcp.x;
                const pipY = mcp.y - (len * 0.5) * Math.cos(bendRad);

                const tipX = mcp.x;
                const tipY = pipY - (len * 0.5) * Math.cos(bendRad * 1.8);

                ctx.strokeStyle = 'rgba(249, 115, 22, 0.25)';
                ctx.lineWidth = 20;
                ctx.lineCap = 'round';
                ctx.beginPath();
                ctx.moveTo(mcp.x, mcp.y);
                ctx.lineTo(pipX, pipY);
                ctx.lineTo(tipX, tipY);
                ctx.stroke();

                ctx.strokeStyle = '#0284c7';
                ctx.lineWidth = 6;
                ctx.beginPath();
                ctx.moveTo(mcp.x, mcp.y);
                ctx.lineTo(pipX, pipY);
                ctx.stroke();

                ctx.strokeStyle = '#38bdf8';
                ctx.lineWidth = 5;
                ctx.beginPath();
                ctx.moveTo(pipX, pipY);
                ctx.lineTo(tipX, tipY);
                ctx.stroke();

                ctx.fillStyle = '#f43f5e';
                ctx.beginPath();
                ctx.arc(mcp.x, mcp.y, 7, 0, Math.PI * 2);
                ctx.fill();

                ctx.fillStyle = '#fbbf24';
                ctx.beginPath();
                ctx.arc(pipX, pipY, 6, 0, Math.PI * 2);
                ctx.fill();

                ctx.fillStyle = '#34d399';
                ctx.beginPath();
                ctx.arc(tipX, tipY, 5, 0, Math.PI * 2);
                ctx.fill();
            });
        }

        async function fetchTelemetry() {
            if (isFetching) return;
            isFetching = true;
            try {
                const res = await fetch('/data');
                const data = await res.json();

                targetBend = data.bend;
                document.getElementById('val-bend').innerText = data.bend + '%';
                document.getElementById('val-pressure').innerText = data.pressure.toFixed(1) + ' kPa';

                const statusTag = document.getElementById('air-status-tag');
                if (data.valve) {
                    statusTag.innerText = "RELEASING";
                    statusTag.className = "air-status air-releasing";
                } else if (data.pump > 0) {
                    statusTag.innerText = "PUMP " + data.pump + "%";
                    statusTag.className = "air-status air-pumping";
                } else {
                    statusTag.innerText = "HOLDING";
                    statusTag.className = "air-status air-holding";
                }

                const badge = document.getElementById('state-badge');
                badge.innerText = data.state;
                badge.className = 'badge badge-' + data.state.replace(' ', '-');
            } catch (err) {}
            isFetching = false;
        }

        setInterval(fetchTelemetry, 30); 

        function loop() {
            currentBend += (targetBend - currentBend) * 0.25; 
            renderSkeletalHand(currentBend);
            requestAnimationFrame(loop);
        }
        loop();
    </script>
</body>
</html>
)rawliteral";
  return html;
}

float readFilteredPressure(int &outAvgADC) {
  long adcSum = 0;
  for (int i = 0; i < 16; i++) {
    adcSum += analogRead(PIN_PRESSURE_SENSOR);
    delayMicroseconds(50);
  }
  outAvgADC = adcSum / 16;

  int clampedADC = constrain(outAvgADC, ADC_ZERO_OFFSET, ADC_MAX_SCALE);
  float rawPressure = map(clampedADC, ADC_ZERO_OFFSET, ADC_MAX_SCALE, 0, 1000) / 10.0f;

  filteredPressure = (0.2f * rawPressure) + (0.8f * filteredPressure);
  return filteredPressure;
}

void handleRoot() {
  server.send(200, "text/html", getDashboardHTML());
}

void handleData() {
  String json = "{\"angle\":" + String(currentDevAngle, 1) + 
                ",\"bend\":" + String(currentBendPct) + 
                ",\"pressure\":" + String(currentPressure, 1) + 
                ",\"pump\":" + String(pumpDutyCycle) + 
                ",\"valve\":" + String(isRelayActive ? "true" : "false") + 
                ",\"state\":\"" + currentState + "\"}";
  server.send(200, "application/json", json);
}

void handleSetAirMode() {
  if (server.hasArg("mode")) {
    String nextMode = server.arg("mode");
    if (nextMode == "AUTO" && activePneumaticMode != "AUTO") {
      lastAutoToggle = millis();
      autoRelayState = false;
    }
    activePneumaticMode = nextMode;
  }
  if (server.hasArg("speed")) {
    userSelectedSpeed = constrain(server.arg("speed").toInt(), 20, 100);
  }
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  // High-Speed 400kHz I2C Mode
  Wire.begin(21, 22);
  Wire.setClock(400000); 

  // ADC Attenuation for ESP32 Core v3.x (0-3.3V range)
  analogSetPinAttenuation(PIN_PRESSURE_SENSOR, ADC_11db);

  // L298N Motor Pins setup (Pump)
  pinMode(PIN_PUMP_IN1, OUTPUT);
  pinMode(PIN_PUMP_IN2, OUTPUT);
  digitalWrite(PIN_PUMP_IN1, HIGH); // IN1 HIGH
  digitalWrite(PIN_PUMP_IN2, LOW);  // IN2 LOW

  // Relay Pin setup (Controls the 2 Solenoid Valves)
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, LOW); // Relay OFF initially (Air IN)

  // Motor PWM setup for ESP32 Core v3.x
  ledcAttach(PIN_PUMP_ENA, PWM_FREQ, PWM_RES);
  ledcWrite(PIN_PUMP_ENA, 0); 

  // MPU6050 Initialization
  Wire.beginTransmission(MPU_ADDR);
  Wire.write(0x6B);
  Wire.write(0);
  Wire.endTransmission(true);

  // Wi-Fi Connection
  WiFi.begin(YOUR_WIFI_NAME, YOUR_WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(200);
  }

  Serial.print("Dashboard URL: http://");
  Serial.println(WiFi.localIP());

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/setAirMode", handleSetAirMode);
  server.begin();
}

void loop() {
  server.handleClient();

  unsigned long currentMillis = millis();
  if (currentMillis - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = currentMillis;

    // Fast MPU6050 Read
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x3B);
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 6);

    float rawX = (float)(int16_t)(Wire.read() << 8 | Wire.read());
    float rawY = (float)(int16_t)(Wire.read() << 8 | Wire.read());
    float rawZ = (float)(int16_t)(Wire.read() << 8 | Wire.read());

    // Compute Vector Angle
    float magCurr = sqrt(rawX * rawX + rawY * rawY + rawZ * rawZ);
    float dotProduct = (rawX * REF_X) + (rawY * REF_Y) + (rawZ * REF_Z);
    float cosTheta = constrain(dotProduct / (magCurr * MAG_REF), -1.0f, 1.0f);
    currentDevAngle = acos(cosTheta) * 180.0f / M_PI;

    // Read Pressure Sensor (display-only telemetry; does not control relay)
    int avgADC = 0;
    currentPressure = readFilteredPressure(avgADC);

    // Gesture Mapping
    if (currentDevAngle < THRESHOLD_STRAIGHT_MAX) {
      currentState = "STRAIGHT";
      currentBendPct = map((int)currentDevAngle, 0, (int)THRESHOLD_STRAIGHT_MAX, 0, 30);
    } else if (currentDevAngle < THRESHOLD_HALF_MAX) {
      currentState = "HALF FOLDED";
      currentBendPct = map((int)currentDevAngle, (int)THRESHOLD_STRAIGHT_MAX, (int)THRESHOLD_HALF_MAX, 31, 70);
    } else {
      currentState = "FULL FOLDED";
      currentBendPct = map((int)currentDevAngle, (int)THRESHOLD_HALF_MAX, 160, 71, 100);
    }
    currentBendPct = constrain(currentBendPct, 0, 100);

    // Pump speed follows user slider except when holding air
    pumpDutyCycle = userSelectedSpeed;

    // Independent Pneumatic Mode & Relay Logic (no pressure sensor dependency)
    if (activePneumaticMode == "INFLATE") {
      isRelayActive = false; // Air IN
    } 
    else if (activePneumaticMode == "DEFLATE") {
      isRelayActive = true;  // Air OUT / Release
    } 
    else if (activePneumaticMode == "HOLD") {
      pumpDutyCycle = 0;     // Stop pump during hold
    } 
    else {
      // AUTO MODE: Toggle Relay ON for 3s, OFF for 3s continuously
      if (currentMillis - lastAutoToggle >= 3000) {
        lastAutoToggle = currentMillis;
        autoRelayState = !autoRelayState;
      }
      isRelayActive = autoRelayState; 
    }

    // Drive Outputs
    digitalWrite(PIN_RELAY, isRelayActive ? HIGH : LOW);
    
    int pwmDuty = map(pumpDutyCycle, 0, 100, 0, 255);
    ledcWrite(PIN_PUMP_ENA, pwmDuty);

    if (currentMillis - lastSerialLog >= SERIAL_INTERVAL) {
      lastSerialLog = currentMillis;
      Serial.print("Mode: ");
      Serial.print(activePneumaticMode);
      Serial.print(" | Relay: ");
      Serial.print(isRelayActive ? "ON (OUT)" : "OFF (IN)");
      Serial.print(" | Pump%: ");
      Serial.print(pumpDutyCycle);
      Serial.print(" | ADC: ");
      Serial.print(avgADC);
      Serial.print(" | Pressure: ");
      Serial.println(currentPressure, 1);
    }
  }
}
