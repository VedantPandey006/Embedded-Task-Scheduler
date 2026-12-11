#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <math.h>

#include "task.h"
#include "scheduler.h"

// =====================================================
// 1. HARDWARE CONFIGURATION
// =====================================================

#define DHTPIN       4
#define DHTTYPE      DHT22

#define TRIG_PIN     19
#define ECHO_PIN     18

#define LDR_PIN      34
#define LED_PIN      25
#define BUZZER_PIN   26

#define LCD_ADDRESS  0x27
#define LCD_COLUMNS  16
#define LCD_ROWS     2

// Change to LOW if your LDR module outputs LOW in darkness.
const int DARK_LEVEL = HIGH;

DHT dht(DHTPIN, DHTTYPE);
LiquidCrystal_I2C lcd(LCD_ADDRESS, LCD_COLUMNS, LCD_ROWS);

Scheduler scheduler;

// =====================================================
// 2. CONFIGURATION
// =====================================================

const unsigned long DISTANCE_INTERVAL_MS = 250;
const unsigned long LDR_INTERVAL_MS = 200;
const unsigned long LCD_INTERVAL_MS = 500;
const unsigned long BUZZER_DURATION_MS = 1000;
const unsigned long DHT_MIN_INTERVAL_MS = 2000;

// Environmental emergency threshold.
const float TEMP_EMERGENCY_THRESHOLD_C = 50.0f;

// Environmental emergency rearms when temperature falls
// below this threshold.
const float TEMP_EMERGENCY_REARM_C = 48.0f;

// Ultrasonic thresholds.
const float ULTRASONIC_EMERGENCY_CM = 5.0f;
const float ULTRASONIC_EMERGENCY_REARM_CM = 7.0f;

const float NORMAL_DETECTION_MIN_CM = 5.0f;
const float NORMAL_DETECTION_MAX_CM = 20.0f;
const float NORMAL_DETECTION_REARM_CM = 22.0f;

// =====================================================
// 3. TASK DEFINITIONS
// =====================================================

// Existing predefined tasks.
Task t1(1, "Normal Task", 2, 0, 8, 20);
Task t2(2, "Urgent Task", 3, 0, 2, 4);

// DHT22 tasks.
Task dhtHardcodedTask(3, "DHT22 Read Task", 2, 0, 1, 20);
Task manualDhtTask(4, "DHT22 Manual Task", 2, 0, 1, 20);

// Sensor event tasks.
Task darknessTask(5, "LDR Darkness Task", 2, 0, 1, 20);
Task ultrasonicTask(6, "Ultrasonic Detection Task", 2, 0, 1, 20);

// Three separate emergency tasks.
Task emergencyTask(7, "Emergency Alert", 0, 0, 1, 5);
Task manualEmergencyTask(8, "Manual Emergency Task", 0, 0, 1, 5);
Task environmentalEmergencyTask(
    9, "Environmental Emergency Task", 0, 0, 1, 5
);

// =====================================================
// 4. TASK REGISTRATION FLAGS
// =====================================================

bool manualDhtTaskRegistered = false;
bool darknessTaskRegistered = false;
bool ultrasonicTaskRegistered = false;

bool emergencyTaskRegistered = false;
bool manualEmergencyTaskRegistered = false;
bool environmentalEmergencyTaskRegistered = false;

// =====================================================
// 5. SENSOR DATA AND EVENT FLAGS
// =====================================================

float temperature = NAN;
float humidity = NAN;
float distanceCm = -1.0f;

// Distance at which the normal detection event occurred.
float ultrasonicEventDistance = -1.0f;

int ldrState = HIGH;

bool darknessActive = false;
bool ledActivatedByTask = false;

bool normalDistanceEventActive = false;
bool ultrasonicEmergencyActive = false;
bool environmentalEmergencyActive = false;

// Pending events allow sensor events detected before the
// scheduler starts to wait until a scheduling mode is active.
bool darknessEventPending = false;
bool ultrasonicEventPending = false;
bool ultrasonicEmergencyPending = false;

// =====================================================
// 6. TIMERS
// =====================================================

unsigned long lastDistanceRead = 0;
unsigned long lastLdrRead = 0;
unsigned long lastLcdUpdate = 0;

unsigned long buzzerOffAt = 0;

unsigned long lastDhtRead = 0;
bool dhtReadAttempted = false;

// =====================================================
// 7. TASK REQUEST HELPER
// =====================================================

bool requestTask(Task* task, bool& registered)
{
    if (task == nullptr)
    {
        return false;
    }

    if (!scheduler.isLiveActive())
    {
        return false;
    }

    // First request: add this task to the scheduler.
    if (!registered)
    {
        if (!scheduler.addTask(task))
        {
            Serial.print("[ERROR] Could not register task: ");
            Serial.println(task->getName().c_str());

            return false;
        }

        registered = true;

        Serial.print("[TASK REGISTERED] ");
        Serial.println(task->getName().c_str());

        return true;
    }

    // Allow a new event after the previous execution completes.
    if (task->getState() == TaskState::COMPLETED)
    {
        task->reset();
        task->setState(TaskState::READY);

        Serial.print("[TASK RE-QUEUED] ");
        Serial.println(task->getName().c_str());

        return true;
    }

    // The task is already waiting or running.
    if (task->getState() == TaskState::READY ||
        task->getState() == TaskState::RUNNING)
    {
        return true;
    }

    // Do not duplicate a task already in another state.
    return false;
}

// =====================================================
// 8. PENDING EVENT HANDLER
// =====================================================

void servicePendingEvents()
{
    if (!scheduler.isLiveActive())
    {
        return;
    }

    // Darkness event.
    if (darknessEventPending)
    {
        if (requestTask(&darknessTask, darknessTaskRegistered))
        {
            darknessEventPending = false;
        }
    }

    // Normal ultrasonic detection event.
    if (ultrasonicEventPending)
    {
        if (requestTask(&ultrasonicTask, ultrasonicTaskRegistered))
        {
            ultrasonicEventPending = false;
        }
    }

    // Distance-based emergency.
    if (ultrasonicEmergencyPending)
    {
        if (requestTask(&emergencyTask, emergencyTaskRegistered))
        {
            ultrasonicEmergencyPending = false;
        }
    }
}

// =====================================================
// 9. DHT22 READING
//
// DHT22 is read only when a DHT task executes.
// =====================================================

void performDHTReading()
{
    unsigned long now = millis();

    // Enforce minimum 2-second interval between read attempts.
    if (dhtReadAttempted &&
        now - lastDhtRead < DHT_MIN_INTERVAL_MS)
    {
        Serial.println("[DHT22] Reading skipped - minimum interval not reached.");
        return;
    }

    lastDhtRead = now;
    dhtReadAttempted = true;

    float newHumidity = dht.readHumidity();
    float newTemperature = dht.readTemperature();

    if (isnan(newHumidity) || isnan(newTemperature))
    {
        Serial.println("[DHT22] Sensor reading failed.");
        return;
    }

    humidity = newHumidity;
    temperature = newTemperature;

    Serial.println();
    Serial.println("========== DHT22 READING ==========");

    Serial.print("Temperature: ");
    Serial.print(temperature);
    Serial.println(" C");

    Serial.print("Humidity: ");
    Serial.print(humidity);
    Serial.println(" %");

    Serial.println("===================================");

    // Independent environmental emergency.
    if (temperature >= TEMP_EMERGENCY_THRESHOLD_C &&
        !environmentalEmergencyActive)
    {
        environmentalEmergencyActive = true;

        Serial.println();
        Serial.println("[ENVIRONMENT] HIGH TEMPERATURE EMERGENCY!");

        if (scheduler.isLiveActive())
        {
            requestTask(
                &environmentalEmergencyTask,
                environmentalEmergencyTaskRegistered
            );
        }
    }

    // Rearm environmental emergency after temperature drops.
    if (temperature < TEMP_EMERGENCY_REARM_C)
    {
        environmentalEmergencyActive = false;
    }
}

// =====================================================
// 10. ULTRASONIC MEASUREMENT
//
// Distance is measured silently.
// It is printed only when the detection task executes.
// =====================================================

float measureUltrasonicDistance()
{
    digitalWrite(TRIG_PIN, LOW);
    delayMicroseconds(2);

    digitalWrite(TRIG_PIN, HIGH);
    delayMicroseconds(10);

    digitalWrite(TRIG_PIN, LOW);

    unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);

    if (duration == 0)
    {
        return -1.0f;
    }

    return duration * 0.0343f / 2.0f;
}

// =====================================================
// 11. BUZZER
// =====================================================

void startBuzzer()
{
    digitalWrite(BUZZER_PIN, HIGH);

    buzzerOffAt = millis() + BUZZER_DURATION_MS;

    Serial.println("[BUZZER] ON");
}

void updateBuzzer()
{
    if (buzzerOffAt != 0 && millis() >= buzzerOffAt)
    {
        digitalWrite(BUZZER_PIN, LOW);

        buzzerOffAt = 0;

        Serial.println("[BUZZER] OFF");
    }
}

// =====================================================
// 12. ULTRASONIC EVENT MONITOR
//
// Distance <= 5 cm:
//     Emergency task.
//
// Distance > 5 cm and < 20 cm:
//     Normal detection task.
//
// Emergency rearms above 7 cm.
// Normal detection rearms above 22 cm.
// =====================================================

void monitorUltrasonic()
{
    unsigned long now = millis();

    if (now - lastDistanceRead < DISTANCE_INTERVAL_MS)
    {
        return;
    }

    lastDistanceRead = now;

    float measured = measureUltrasonicDistance();

    // Ignore invalid readings for event decisions.
    if (measured < 0)
    {
        return;
    }

    distanceCm = measured;

    // -------------------------------------------------
    // Distance-based emergency.
    // -------------------------------------------------

    if (distanceCm <= ULTRASONIC_EMERGENCY_CM &&
        !ultrasonicEmergencyActive)
    {
        ultrasonicEmergencyActive = true;
        ultrasonicEmergencyPending = true;

        Serial.println("[ULTRASONIC] EMERGENCY CONDITION!");
    }

    // Rearm the emergency after the object moves away.
    if (distanceCm > ULTRASONIC_EMERGENCY_REARM_CM)
    {
        ultrasonicEmergencyActive = false;
    }

    // -------------------------------------------------
    // Normal object detection.
    // -------------------------------------------------

    if (distanceCm > NORMAL_DETECTION_MIN_CM &&
        distanceCm < NORMAL_DETECTION_MAX_CM &&
        !normalDistanceEventActive)
    {
        normalDistanceEventActive = true;

        ultrasonicEventDistance = distanceCm;
        ultrasonicEventPending = true;
    }

    // Rearm normal detection after the object moves away.
    if (distanceCm > NORMAL_DETECTION_REARM_CM)
    {
        normalDistanceEventActive = false;
    }
}

// =====================================================
// 13. LDR MONITOR
//
// LED starts OFF.
// Darkness task must execute before LED turns ON.
// Light detection turns the LED OFF immediately.
// =====================================================

void monitorLDR()
{
    unsigned long now = millis();

    if (now - lastLdrRead < LDR_INTERVAL_MS)
    {
        return;
    }

    lastLdrRead = now;

    ldrState = digitalRead(LDR_PIN);

    bool isDark = (ldrState == DARK_LEVEL);

    if (isDark)
    {
        if (!darknessActive)
        {
            darknessActive = true;
            darknessEventPending = true;

            Serial.println("[LDR] Darkness detected.");
        }
    }
    else
    {
        if (darknessActive)
        {
            darknessActive = false;
            darknessEventPending = false;

            // Light switches the LED OFF.
            digitalWrite(LED_PIN, LOW);
            ledActivatedByTask = false;

            Serial.println("[LDR] Light detected. LED OFF.");
        }
    }
}

// =====================================================
// 14. LCD UPDATE
//
// Uses cached sensor values.
// Does not read the DHT22.
// =====================================================

void updateLCD()
{
    unsigned long now = millis();

    if (now - lastLcdUpdate < LCD_INTERVAL_MS)
    {
        return;
    }

    lastLcdUpdate = now;

    char line1[17];
    char line2[17];

    if (!isnan(temperature) && !isnan(humidity))
    {
        snprintf(
            line1,
            sizeof(line1),
            "T:%4.1fC H:%2.0f%%",
            temperature,
            humidity
        );
    }
    else
    {
        snprintf(line1, sizeof(line1), "T:--.-C H:--%%");
    }

    if (distanceCm >= 0)
    {
        snprintf(
            line2,
            sizeof(line2),
            "D:%3.0fcm L:%s",
            distanceCm,
            darknessActive ? "Dark" : "Light"
        );
    }
    else
    {
        snprintf(
            line2,
            sizeof(line2),
            "D:--- L:%s",
            darknessActive ? "Dark" : "Light"
        );
    }

    lcd.setCursor(0, 0);
    lcd.print("                ");
    lcd.setCursor(0, 0);
    lcd.print(line1);

    lcd.setCursor(0, 1);
    lcd.print("                ");
    lcd.setCursor(0, 1);
    lcd.print(line2);
}

// =====================================================
// 15. EXECUTED TASK HANDLER
//
// Hardware actions happen when the scheduler executes
// a task, not simply when a task is registered.
// =====================================================

void handleExecutedTask()
{
    Task* executed = scheduler.consumeExecutedTask();

    if (executed == nullptr)
    {
        return;
    }

    String taskName = executed->getName().c_str();

    Serial.print("[TASK EXECUTED] ");
    Serial.println(taskName);

    // -------------------------------------------------
    // DHT22 tasks.
    // -------------------------------------------------

    if (taskName == "DHT22 Read Task" ||
        taskName == "DHT22 Manual Task")
    {
        performDHTReading();
    }

    // -------------------------------------------------
    // Darkness task controls LED activation.
    // -------------------------------------------------

    else if (taskName == "LDR Darkness Task")
    {
        if (darknessActive)
        {
            digitalWrite(LED_PIN, HIGH);
            ledActivatedByTask = true;

            Serial.println("[LED] ON - Darkness Task executed.");
        }
        else
        {
            Serial.println(
                "[LED] Darkness cleared before task execution."
            );
        }
    }

    // -------------------------------------------------
    // Ultrasonic distance emergency.
    // -------------------------------------------------

    else if (taskName == "Emergency Alert")
    {
        Serial.println("!!! ULTRASONIC EMERGENCY TASK !!!");

        startBuzzer();
    }

    // -------------------------------------------------
    // Manual emergency.
    // -------------------------------------------------

    else if (taskName == "Manual Emergency Task")
    {
        Serial.println("!!! MANUAL EMERGENCY TASK !!!");

        startBuzzer();
    }

    // -------------------------------------------------
    // Independent environmental emergency.
    // -------------------------------------------------

    else if (taskName == "Environmental Emergency Task")
    {
        Serial.println("!!! ENVIRONMENTAL EMERGENCY TASK !!!");

        Serial.print("Temperature: ");
        Serial.print(temperature);
        Serial.println(" C");

        startBuzzer();
    }

    // -------------------------------------------------
    // Normal ultrasonic detection.
    // Print the distance captured when the event occurred.
    // -------------------------------------------------

    else if (taskName == "Ultrasonic Detection Task")
    {
        Serial.print("[ULTRASONIC TASK] Event distance: ");
        Serial.print(ultrasonicEventDistance);
        Serial.println(" cm");
    }

    // -------------------------------------------------
    // Existing predefined tasks.
    // -------------------------------------------------

    else if (taskName == "Normal Task" ||
             taskName == "Urgent Task")
    {
        Serial.print("[SCHEDULER] Completed event for: ");
        Serial.println(taskName);
    }
}

// =====================================================
// 16. SERIAL MENU
// =====================================================

void printMenu()
{
    Serial.println();
    Serial.println("========== TASK SCHEDULER ==========");
    Serial.println("1 - Start FCFS");
    Serial.println("2 - Start Priority Scheduling");
    Serial.println("3 - Start Round Robin");
    Serial.println("4 - Start Adaptive Scheduling");
    Serial.println("5 - Stop Scheduler");
    Serial.println("D - Request manual DHT22 task");
    Serial.println("E - Trigger manual emergency task");
    Serial.println("M - Show menu");
    Serial.println("====================================");
}

// =====================================================
// 17. SERIAL COMMAND HANDLER
// =====================================================

void handleSerialCommand()
{
    if (!Serial.available())
    {
        return;
    }

    char command = Serial.read();

    if (command >= 'a' && command <= 'z')
    {
        command -= ('a' - 'A');
    }

    switch (command)
    {
        case '1':
            scheduler.startLive(SchedulingMode::FCFS);
            break;

        case '2':
            scheduler.startLive(SchedulingMode::PRIORITY);
            break;

        case '3':
            scheduler.startLive(SchedulingMode::ROUND_ROBIN);
            break;

        case '4':
            scheduler.startLive(SchedulingMode::ADAPTIVE);
            break;

        case '5':
            scheduler.stopLive();

            digitalWrite(BUZZER_PIN, LOW);
            buzzerOffAt = 0;

            break;

        case 'D':
            if (!requestTask(&manualDhtTask, manualDhtTaskRegistered))
            {
                if (!scheduler.isLiveActive())
                {
                    Serial.println(
                        "[DHT] Start a scheduling mode first."
                    );
                }
            }
            break;

        case 'E':
            if (!requestTask(
                    &manualEmergencyTask,
                    manualEmergencyTaskRegistered))
            {
                if (!scheduler.isLiveActive())
                {
                    Serial.println(
                        "[EMERGENCY] Start a scheduling mode first."
                    );
                }
            }
            break;

        case 'M':
            printMenu();
            break;

        case '\r':
        case '\n':
            break;

        default:
            Serial.println(
                "[SERIAL] Unknown command. Send M for menu."
            );
            break;
    }
}

// =====================================================
// 18. SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    pinMode(TRIG_PIN, OUTPUT);
    pinMode(ECHO_PIN, INPUT);

    pinMode(LDR_PIN, INPUT);

    pinMode(LED_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    // Ensure the LED and buzzer remain OFF at startup.
    digitalWrite(LED_PIN, LOW);
    digitalWrite(BUZZER_PIN, LOW);
    digitalWrite(TRIG_PIN, LOW);

    dht.begin();

    Wire.begin(21, 22);

    lcd.init();
    lcd.backlight();

    lcd.setCursor(0, 0);
    lcd.print("Task Scheduler");

    lcd.setCursor(0, 1);
    lcd.print("Starting...");

    // Register only predefined normal and DHT tasks.
    if (!scheduler.addTask(&t1))
    {
        Serial.println("[ERROR] Could not register Normal Task.");
    }

    if (!scheduler.addTask(&t2))
    {
        Serial.println("[ERROR] Could not register Urgent Task.");
    }

    if (!scheduler.addTask(&dhtHardcodedTask))
    {
        Serial.println("[ERROR] Could not register DHT task.");
    }

    // IMPORTANT:
    // Do not register event-triggered tasks here.
    // They are added only when their events occur.

    Serial.println();
    Serial.println("ESP32 Task Scheduler initialized.");

    Serial.println("[INFO] LED starts OFF.");
    Serial.println("[INFO] Darkness Task controls LED activation.");
    Serial.println("[INFO] Ultrasonic emergency: <= 5 cm.");
    Serial.println("[INFO] Environmental emergency: >= 50 C.");
    Serial.println("[INFO] Manual emergency command: E.");
    Serial.println("[INFO] Manual DHT22 command: D.");

    printMenu();
}

// =====================================================
// 19. MAIN LOOP
// =====================================================

void loop()
{
    handleSerialCommand();

    // Monitor sensor events.
    monitorUltrasonic();
    monitorLDR();

    // Add pending sensor events when the scheduler is active.
    servicePendingEvents();

    // LCD uses cached data.
    updateLCD();

    // Run one live scheduler step.
    if (scheduler.isLiveActive())
    {
        scheduler.updateLive();

        handleExecutedTask();
    }

    // Switch buzzer off when its duration expires.
    updateBuzzer();

    delay(10);
}