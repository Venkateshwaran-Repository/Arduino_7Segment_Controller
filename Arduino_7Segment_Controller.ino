/**
 * @file Arduino_7Segment_Controller.ino
 * @brief Industrial standard 7-Segment display controller with diagnostics.
 * @author Venkateshwaran Selvam
 * @date 2026-06-07
 */

#include <Arduino.h>

// --- பின்கள் வரையறை (Pin Definitions using Constants) ---
// Tinkercad வரைபடத்தின்படி உங்கள் பின்களை இங்கு சரிபார்த்து மாற்றிக் கொள்ளவும்.
constexpr uint8_t PIN_A = 6;
constexpr uint8_t PIN_B = 5;
constexpr uint8_t PIN_C = 3;
constexpr uint8_t PIN_D = 9;
constexpr uint8_t PIN_E = 8;
constexpr uint8_t PIN_F = 7;
constexpr uint8_t PIN_G = 2;

constexpr uint32_t DISPLAY_INTERVAL_MS = 2000; // 2 வினாடி இடைவெளி (International Standard Standard for Timers)
constexpr uint32_t SERIAL_BAUD_RATE = 9600;

// அனைத்து செக்மெண்ட் பின்களின் தொகுப்பு (Array for easier iteration)
const uint8_t SEGMENT_PINS[] = {PIN_A, PIN_B, PIN_C, PIN_D, PIN_E, PIN_F, PIN_G};
const uint8_t TOTAL_SEGMENTS = sizeof(SEGMENT_PINS) / sizeof(SEGMENT_PINS[0]);

// --- 7-Segment Truth Table (Common Cathode) ---
// 0 முதல் 9 வரையிலான எண்களுக்கான பைனரி மேப்பிங் (Bitmask: A B C D E F G)
const uint8_t NUMBER_LOOKUP_TABLE[10] = {
    0b1111110, // 0
    0b0110000, // 1
    0b1101101, // 2
    0b1111001, // 3
    0b0110011, // 4
    0b1011011, // 5
    0b1011111, // 6
    0b1110000, // 7
    0b1111111, // 8
    0b1111011  // 9
};

// --- கணினி கண்டறிதல் செயல்பாடுகள் (Self-Diagnostic Functions) ---

/**
 * @brief லேப்டாப் டெர்மினல் மற்றும் பின்களைத் தயார் செய்யும் செயல்பாடு.
 */
void initializeSystem() {
    Serial.begin(SERIAL_BAUD_RATE);
    while (!Serial) {
        ; // சீரியல் போர்ட் இணையும் வரை காத்திருக்கவும் (For Leonardo/Micro boards)
    }
    
    Serial.println(F("============================================="));
    Serial.println(F("[SYSTEM INFO] 7-Segment Diagnostics Booting..."));
    Serial.println(F("============================================="));

    // பின்களை அவுட்புட்டாக மாற்றி, சுயபரிசோதனை செய்தல்
    for (uint8_t i = 0; i < TOTAL_SEGMENTS; i++) {
        pinMode(SEGMENT_PINS[i], OUTPUT);
        digitalWrite(SEGMENT_PINS[i], LOW); // தொடக்கத்தில் அனைத்தையும் அணைக்கவும்
        
        // எக்ஸ்ப்ஷன் ஹேண்ட்லிங்: பின் நம்பர் சரியாக உள்ளதா எனப் பார்த்தல்
        if (SEGMENT_PINS[i] < 2 || SEGMENT_PINS[i] > 13) {
            Serial.print(F("[CRITICAL ERROR] Invalid Pin assigned to segment index: "));
            Serial.println(i);
        }
    }
    Serial.println(F("[SUCCESS] All IO Pins configured successfully."));
}

/**
 * @brief வன்பொருள் பரிசோதனை (Hardware Segment Test)
 * ஒவ்வொரு எல்.ஈ.டி விளக்காக எரியச் செய்து லேப்டாப்பில் காட்டும். 
 * ஏதேனும் விளக்கு எரியவில்லை எனில், அந்த பின்னினுடைய ஒயரைச் சரிபார்க்க வேண்டும்.
 */
void runHardwareDiagnostics() {
    Serial.println(F("[DIAGNOSTICS] Starting individual LED segment testing..."));
    char segmentNames[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G'};

    for (uint8_t i = 0; i < TOTAL_SEGMENTS; i++) {
        Serial.print(F("[TESTING] Segment "));
        Serial.print(segmentNames[i]);
        Serial.print(F(" on Arduino Pin "));
        Serial.println(SEGMENT_PINS[i]);

        digitalWrite(SEGMENT_PINS[i], HIGH); // விளக்கை ஆன் செய்யவும்
        delay(300);                          // சிறிய இடைவெளி
        digitalWrite(SEGMENT_PINS[i], LOW);  // விளக்கை ஆஃப் செய்யவும்
    }
    Serial.println(F("[DIAGNOSTICS] Test complete. If any LED did not blink, check wiring/resistor."));
    Serial.println(F("---------------------------------------------"));
}

/**
 * @brief குறிப்பிட்ட எண்ணை டிஸ்ப்ளேவில் காட்டுவதற்கான முக்கிய செயல்பாடு.
 * @param number காட்ட வேண்டிய எண் (0 - 9)
 */
bool displayNumber(int8_t number) {
    // எக்ஸ்செப்ஷன் ஹேண்ட்லிங் (Exception / Bound Handling)
    if (number < 0 || number > 9) {
        Serial.print(F("[EXCEPTION ERROR] Out of range value received: "));
        Serial.println(number);
        return false; // பிழை ஏற்பட்டால் செயல்பாடு நின்றுவிடும்
    }

    uint8_t bitmask = NUMBER_LOOKUP_TABLE[number];

    // பிட்மாஸ்க் (Bitmask) முறையில் அதிவேகமாக செக்மெண்ட்களை ஆன்/ஆஃப் செய்தல்
    for (uint8_t i = 0; i < TOTAL_SEGMENTS; i++) {
        // பிட் மதிப்பை எடுத்து (A முதல் G வரை) பின்னுக்கு அனுப்புதல்
        bool pinState = (bitmask >> (6 - i)) & 0x01;
        digitalWrite(SEGMENT_PINS[i], pinState);
    }

    // லேப்டாப் டெர்மினலில் தற்போதைய நிலையை அச்சிடுதல்
    Serial.print(F("[OUTPUT] Displaying Number: "));
    Serial.print(number);
    Serial.print(F(" | Active Bitmask: 0b"));
    Serial.println(bitmask, BIN);
    
    return true;
}

// --- முதன்மை செயல்பாடுகள் (Main Arduino Functions) ---

void setup() {
    initializeSystem();
    runHardwareDiagnostics(); // சிஸ்டம் ஆன் ஆகும்போது ஒருமுறை விளக்குகள் சோதிக்கப்படும்
}

void loop() {
    // 1 முதல் 9 வரை எண்களை 2 வினாடி இடைவெளியில் இயக்குதல்
    for (int8_t currentNum = 1; currentNum <= 9; currentNum++) {
        
        // எண்ணை டிஸ்ப்ளே செய்து, ஏதேனும் பிழை உள்ளதா என சரிபார்த்தல்
        if (!displayNumber(currentNum)) {
            Serial.println(F("[ALERT] Failed to display the current digit due to an internal exception."));
        }
        
        delay(DISPLAY_INTERVAL_MS);
    }
    
    // எக்ஸ்ப்ஷன் ஹேண்ட்லிங் சோதனையை டெர்மினலில் காட்ட ஒரு போலியான தவறு (Testing Exception Handling)
    Serial.println(F("[TEST] Sending an invalid number (15) to verify exception handling:"));
    displayNumber(15); 
    delay(1000);
    
    Serial.println(F("----------------------- Restarting 1-9 Loop -----------------------"));
}