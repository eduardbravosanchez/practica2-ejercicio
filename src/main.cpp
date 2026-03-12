#include <Arduino.h>

// ----------------------------------------------------
// DEFINICIÓN DE PINES
// ----------------------------------------------------

// LED integrado en muchas ESP32-S3
#define LED_PIN 2

// Pulsador que aumenta la frecuencia de parpadeo
#define BTN_UP 18

// Pulsador que disminuye la frecuencia de parpadeo
#define BTN_DOWN 19



// ----------------------------------------------------
// VARIABLES DEL TIMER
// ----------------------------------------------------

// Puntero al hardware timer
hw_timer_t *timer = NULL;

// Mutex para proteger variables compartidas
portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;



// ----------------------------------------------------
// VARIABLES DE CONTROL DEL LED
// ----------------------------------------------------

// Periodo de parpadeo del LED en milisegundos
volatile int blinkPeriod = 500;

// contador de tiempo
volatile int counter = 0;

// estado actual del LED
volatile bool ledState = false;



// ----------------------------------------------------
// VARIABLES PARA ANTIRREBOTE DE PULSADORES
// ----------------------------------------------------

// contadores para detectar estabilidad del botón
volatile uint8_t btnUpState = 0;
volatile uint8_t btnDownState = 0;

// flags que indican que el botón fue pulsado
volatile bool btnUpPressed = false;
volatile bool btnDownPressed = false;

// número de lecturas necesarias para validar pulsación
const int debounceMax = 5;



// ----------------------------------------------------
// INTERRUPCIÓN DEL TIMER
// ----------------------------------------------------
// Se ejecuta cada 1 ms
// ----------------------------------------------------

void IRAM_ATTR onTimer()
{
    // entrar en sección crítica
    portENTER_CRITICAL_ISR(&timerMux);

    // incrementar contador cada milisegundo
    counter++;

    // ------------------------------------------
    // CONTROL DEL PARPADEO DEL LED
    // ------------------------------------------

    if (counter >= blinkPeriod)
    {
        // cambiar estado del LED
        ledState = !ledState;

        digitalWrite(LED_PIN, ledState);

        // reiniciar contador
        counter = 0;
    }

    // ------------------------------------------
    // LECTURA DE PULSADORES
    // ------------------------------------------

    bool up = digitalRead(BTN_UP);
    bool down = digitalRead(BTN_DOWN);

    // -------- ANTIRREBOTE BOTÓN SUBIR --------

    if (up == LOW)
    {
        if (btnUpState < debounceMax)
            btnUpState++;
        else
            btnUpPressed = true;
    }
    else
    {
        btnUpState = 0;
    }

    // -------- ANTIRREBOTE BOTÓN BAJAR --------

    if (down == LOW)
    {
        if (btnDownState < debounceMax)
            btnDownState++;
        else
            btnDownPressed = true;
    }
    else
    {
        btnDownState = 0;
    }

    // salir de sección crítica
    portEXIT_CRITICAL_ISR(&timerMux);
}



// ----------------------------------------------------
// SETUP
// ----------------------------------------------------

void setup()
{
    // configurar LED como salida
    pinMode(LED_PIN, OUTPUT);

    // configurar botones con resistencia pull-up interna
    pinMode(BTN_UP, INPUT_PULLUP);
    pinMode(BTN_DOWN, INPUT_PULLUP);

    Serial.begin(115200);

    // ------------------------------------------
    // CONFIGURACIÓN DEL TIMER
    // ------------------------------------------

    // prescaler = 80
    // 80 MHz / 80 = 1 MHz -> 1 tick = 1 microsegundo

    timer = timerBegin(0, 80, true);

    // asociar función de interrupción
    timerAttachInterrupt(timer, &onTimer, true);

    // interrupción cada 1000 us = 1 ms
    timerAlarmWrite(timer, 1000, true);

    // activar timer
    timerAlarmEnable(timer);
}



// ----------------------------------------------------
// LOOP PRINCIPAL
// ----------------------------------------------------

void loop()
{
    // ------------------------------------------
    // SI SE PULSA BOTÓN SUBIR FRECUENCIA
    // ------------------------------------------

    if (btnUpPressed)
    {
        portENTER_CRITICAL(&timerMux);

        btnUpPressed = false;

        // disminuir periodo -> aumenta frecuencia
        blinkPeriod -= 50;

        // limitar frecuencia máxima
        if (blinkPeriod < 50)
            blinkPeriod = 50;

        portEXIT_CRITICAL(&timerMux);

        Serial.println("Frecuencia aumentada");
    }



    // ------------------------------------------
    // SI SE PULSA BOTÓN BAJAR FRECUENCIA
    // ------------------------------------------

    if (btnDownPressed)
    {
        portENTER_CRITICAL(&timerMux);

        btnDownPressed = false;

        // aumentar periodo -> disminuye frecuencia
        blinkPeriod += 50;

        // limitar frecuencia mínima
        if (blinkPeriod > 2000)
            blinkPeriod = 2000;

        portEXIT_CRITICAL(&timerMux);

        Serial.println("Frecuencia reducida");
    }
}