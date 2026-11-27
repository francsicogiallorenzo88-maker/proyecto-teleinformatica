
#include <WiFi.h> // Esto es lo que conecta la Conexion Wifi del ESP32
#include <ThingSpeak.h> // Esto envia datos al ThingSpeak (hizo falta poner una libreria)
#include <DHT.h> // Sensor DHT22 (La temperatura)
#include "credenciales.
// Pines

#define DHTPIN 15
#define DHTTYPE DHT22

const int pinLED = 13; 
const int pinLDR = 34;

DHT dht(DHTPIN, DHTTYPE);
WiFiClient client;

// Aca terminan los Pines
// ---
// Aca los Intervalos para las Mediciones

const unsigned long INTERVALO_LECTURA = 2000;
const unsigned long INTERVALO_ENVIO   = 30000;

//Esto evita que el LED parpadee cerca del Limite
const float TEMP_ON  = 30.0; // Significa que se activa con 29 grados o mas
const float TEMP_OFF = 28.0; // Significa que se desactiva con 28 grados o menos
const float LUX_ON   = 100.0; // Significa que se activa con 99 de luz o menos
const float LUX_OFF  = 150.0; // Significa que se desactiva con 140 de luz o mas

// Las ultimas mediciones (NAN Significa que no hay lectura valida)
float hum  = NAN; // La Huemdad en %
float temp = NAN; // La Temperatura en °C
float lux  = NAN; // La Luminosidad en Lux

// El estado de las conidiciones y del actuador
bool calor  = false; // cambia a true si hay temperatura alta
bool oscuro = false; //cambia a true si hay poca luminosidad
bool ledEncendido = false; // el estado del led

//marcas de tiempo para milis
unsigned long ultimaLectura = 0; //momento de la ultima lectura de sensores
unsigned long ultimoEnvio   = 0; //momento del ultimo envio a ThingSpeak

float leerLux() //Lee el LDR Y convierte el valor analogico a Lux
{
  int crudo = analogRead(pinLDR); //valor del ADC
  crudo = constrain(crudo, 1, 4094); 
  float tension = crudo / 4095.0 * 3.3; // Convierte a Voltios
  float resistencia = 2000.0 * tension / (1.0 - tension / 3.3); //La resistencia del Led
  float valor = pow(50.0 * 1e3 * pow(10, 0.7) / resistencia, 1.0 / 0.7);
  return constrain(valor, 0.0, 100000.0);
}

void leerSensores() // Lee los sensores (Temperatura, Humedad y Luz)
//Si el DHT22 Falla, conserva los ultioms valores
{
  float h = dht.readHumidity();
  float t = dht.readTemperature();

  if (isnan(h) || isnan(t)) 
  {
    Serial.println("Error leyendo DHT22");
  } 
  else 
  {
    hum  = h;
    temp = t;
  }

  lux = leerLux();
}

void controlarLED() // Control del Led
{
  if (!isnan(temp)) 
  {
    if (temp >= TEMP_ON)  calor = true;
    if (temp <= TEMP_OFF) calor = false;
  }
  if (!isnan(lux)) 
  {
    if (lux <= LUX_ON)  oscuro = true;
    if (lux >= LUX_OFF) oscuro = false;
  }

  ledEncendido = calor || oscuro;
  digitalWrite(pinLED, ledEncendido ? HIGH : LOW);
}

void mostrarEstado() //Muestra las mediciones en el Monitor Serie
{
  Serial.print("Temperatura: "); Serial.print(temp); Serial.print(" C | ");
  Serial.print("Humedad: ");     Serial.print(hum);  Serial.print(" % | ");
  Serial.print("Luz: ");         Serial.print(lux);  Serial.print(" lux | ");
  Serial.print("LED: ");         Serial.println(ledEncendido ? "ON" : "OFF");
}

void enviarThingSpeak() //Envia las 4 Variables a ThingSpeak
{
  if (WiFi.status() != WL_CONNECTED) 
  {
    Serial.println("Sin WiFi, reconectando..."); //Si el Wifi se cae, intenta Reconectar
    WiFi.begin(ssid, password, 6);
    return;
  }

  if (isnan(temp) || isnan(hum) || isnan(lux)) 
  {
    Serial.println("Todavia no hay lecturas validas");
    return;
  }

  ThingSpeak.setField(1, temp);
  ThingSpeak.setField(2, hum);
  ThingSpeak.setField(3, lux);
  ThingSpeak.setField(4, ledEncendido ? 1 : 0);

  int codigo = ThingSpeak.writeFields(channelID, apiKey);
  if (codigo == 200) Serial.println("Enviado OK");
  else Serial.println("Error: " + String(codigo));
}

void setup() 
{
  Serial.begin(115200); // el Monitor Serie inicia en 115200 baudios
  dht.begin(); // Inicio del Sensor DHT22
  pinMode(pinLED, OUTPUT);
  digitalWrite(pinLED, LOW); //el Led apagado
  analogReadResolution(12);

  WiFi.begin(ssid, password, 6); //conecta Wokwi-GUEST
  Serial.print("Conectando");
  while (WiFi.status() != WL_CONNECTED) 
  {
    delay(500);
    Serial.print(".");
  }
  Serial.println(" Conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP()); // Muestra al IP asignada

  ThingSpeak.begin(client); // Inicia el ThingSpeak con el ciente de red
}

void loop() 
{
  unsigned long ahora = millis(); //tiempo actual en milisegundos

  if (ahora - ultimaLectura >= INTERVALO_LECTURA) // La Primera Tarea, Lee Sensores y Controlar el Led cada 2s
  {
    ultimaLectura = ahora;
    leerSensores();
    controlarLED();
    mostrarEstado();
  }
  if (ahora - ultimoEnvio >= INTERVALO_ENVIO) // La Segunda Tarea, Envia los datos  ThingSpeak cada 30 segundos
  {
    ultimoEnvio = ahora;
    enviarThingSpeak();
  }
}