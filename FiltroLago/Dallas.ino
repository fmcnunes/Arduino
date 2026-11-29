#include <OneWire.h>
#include <DallasTemperature.h>

// Data wire is plugged into digital pin 14 on the Arduino
#define ONE_WIRE_BUS 4

// Setup a oneWire instance to communicate with any OneWire devices
OneWire oneWire(ONE_WIRE_BUS);

// Pass oneWire reference to DallasTemperature library
DallasTemperature sensors(&oneWire);

int temperatureDeviceCount = 0; // Numero de sensores encontrados

float waterTempC = 20;
bool temperatureValid = false;

const unsigned long TEMPERATURE_INTERVAL = 60000;
const unsigned long TEMPERATURE_CONVERSION_TIME = 400;

unsigned long lastTemperatureRequest = 0;
unsigned long temperatureConversionStarted = 0;

bool temperatureConversionPending = false;
bool temperatureFirstRequest = true;

DeviceAddress temperatureAddress;

bool temperatureSensorFound = false;

uint8_t temperatureFailures = 0;

unsigned long lastTemperatureRecovery = 0;

const unsigned long TEMPERATURE_RECOVERY_INTERVAL = 10000;
const uint8_t TEMPERATURE_FAILURE_LIMIT = 2;

void setupTemperatureSensors()
{
    sensors.begin();

    sensors.setWaitForConversion(true);

    temperatureSensorFound =
        sensors.getAddress(temperatureAddress, 0);

    temperatureDeviceCount =
        temperatureSensorFound ? 1 : 0;

    if (temperatureSensorFound)
    {
        sensors.setResolution(temperatureAddress, 11);
        log("[Dallas] Sensor encontrado.");
    }
    else
    {
        log("[Dallas] Sensor nao encontrado.");
    }

    temperatureValid = false;
    temperatureFailures = 0;
}

bool recoverTemperatureSensor()
{
    log("[Dallas] A tentar recuperar OneWire...");

    // Limpar pesquisa anterior
    oneWire.reset_search();

    // Reinicializar biblioteca e pesquisa
    sensors.begin();

    sensors.setWaitForConversion(true);

    temperatureSensorFound =
        sensors.getAddress(temperatureAddress, 0);

    temperatureDeviceCount =
        temperatureSensorFound ? 1 : 0;

    if (temperatureSensorFound)
    {
        sensors.setResolution(temperatureAddress, 11);

        temperatureFailures = 0;

        log("[Dallas] Sensor recuperado.");

        return true;
    }

    log("[Dallas] Sensor continua ausente.");

    return false;
}

void loopTemperatureSensors()
{
    unsigned long now = millis();

    // ==========================================
    // Recuperação quando o sensor está ausente
    // ==========================================

    if (!temperatureSensorFound)
    {
        if (now - lastTemperatureRecovery >=
            TEMPERATURE_RECOVERY_INTERVAL)
        {
            lastTemperatureRecovery = now;

            recoverTemperatureSensor();
        }

        return;
    }

    // ==========================================
    // Verificar conversão terminada
    // ==========================================

    if (temperatureConversionPending &&
        now - temperatureConversionStarted >=
        TEMPERATURE_CONVERSION_TIME)
    {
        float temp = sensors.getTempC(temperatureAddress);

        temperatureConversionPending = false;

        if (temp != DEVICE_DISCONNECTED_C &&
            temp >= -55.0 &&
            temp <= 125.0)
        {
            waterTempC = temp;
            temperatureValid = true;

            temperatureFailures = 0;

            log("[Dallas] Temperatura: %f C", waterTempC);
        }
        else
        {
            temperatureValid = false;

            temperatureFailures++;

            log("[Dallas] Falha de leitura: %d", temperatureFailures);

            if (temperatureFailures >=
                TEMPERATURE_FAILURE_LIMIT)
            {
                temperatureSensorFound = false;
                lastTemperatureRecovery = now;

                log("[Dallas] Sensor perdido. Iniciando recuperacao.");
            }
        }
    }

    // ==========================================
    // Iniciar nova conversão
    // ==========================================

    if (!temperatureConversionPending &&
        temperatureSensorFound &&
        (temperatureFirstRequest ||
         now - lastTemperatureRequest >=
         TEMPERATURE_INTERVAL))
    {
        lastTemperatureRequest = now;
        temperatureFirstRequest = false;

        sensors.requestTemperaturesByAddress(
            temperatureAddress
        );

        temperatureConversionStarted = now;
        temperatureConversionPending = true;
    }
}
