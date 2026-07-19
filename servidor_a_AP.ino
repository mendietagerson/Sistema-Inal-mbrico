#include <WiFi.h>
#include <WebSocketsServer.h>
#include <index.h> // Archivo que contiene la interfaz web HTML

// ======================================================
// CONFIGURACIÓN DE RED WIFI (MODO PUNTO DE ACCESO)
// ======================================================

// Nombre y contraseña de la red WiFi creada por la ESP32
const char* ssid = "Monitoreo_Vacunas_AP";
const char* password = "12345678";

// ======================================================
// CREACIÓN DE SERVIDORES
// ======================================================

// Servidor HTTP para mostrar la página web
WiFiServer httpServer(80);

// Servidor WebSocket para enviar temperatura en tiempo real
WebSocketsServer webSocket = WebSocketsServer(81);

// ======================================================
// CONFIGURACIÓN DE HARDWARE
// ======================================================

// Pin analógico donde está conectado el LM35
const int pinLM35 = 34;

// Variables para controlar el envío periódico de datos
unsigned long ultimoEnvio = 0;

// Intervalo de actualización (1 segundo)
const unsigned long intervalo = 1000;

// ======================================================
// PROTOTIPOS DE FUNCIONES
// ======================================================

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length);
float leerTemperatura();

// ======================================================
// FUNCIÓN SETUP
// Se ejecuta una sola vez al encender la ESP32
// ======================================================

void setup() {

  // Inicializa comunicación serial para monitoreo
  Serial.begin(115200);
  delay(500);

  // Configura el pin del LM35 como entrada analógica
  pinMode(pinLM35, INPUT);

  // ==================================================
  // CREACIÓN DEL PUNTO DE ACCESO WIFI
  // ==================================================

  // La ESP32 crea su propia red WiFi
  WiFi.softAP(ssid, password);

  // Obtiene la dirección IP del servidor
  IPAddress IP = WiFi.softAPIP();

  Serial.println("\n--- Sistema de Monitoreo de Cadena de Frío ---");
  Serial.print("Conectarse al WiFi y entrar a la IP: ");
  Serial.println(IP);

  // ==================================================
  // INICIO DE SERVIDORES
  // ==================================================

  // Inicia servidor HTTP
  httpServer.begin();

  // Inicia servidor WebSocket
  webSocket.begin();

  // Asigna la función que manejará eventos WebSocket
  webSocket.onEvent(webSocketEvent);

  Serial.println("Servidor HTTP y WebSocket iniciados.");
}

// ======================================================
// LOOP PRINCIPAL
// Se ejecuta continuamente
// ======================================================

void loop() {

  // ==================================================
  // 1. ATENDER CLIENTES HTTP
  // ==================================================
  // Cuando un celular o PC entra a la IP de la ESP32,
  // se envía la interfaz web almacenada en index.h
  // ==================================================

  WiFiClient client = httpServer.available();

  if (client) {

    unsigned long start = millis();

    // Espera breve mientras llega la petición
    while (!client.available() && (millis() - start) < 1000) {
      delay(1);
    }

    // Lee la solicitud del navegador
    String req = client.readStringUntil('\r');

    // Limpia el buffer
    client.flush();

    // Obtiene el contenido HTML
    String page = htmlPage();

    // Envía encabezados HTTP
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html; charset=UTF-8");
    client.println("Connection: close");
    client.println("Content-Length: " + String(page.length()));
    client.println();

    // Envía la página web
    client.print(page);

    // Cierra conexión
    client.stop();
  }

  // ==================================================
  // 2. MANTENER ACTIVO EL WEBSOCKET
  // ==================================================
  // Permite la comunicación en tiempo real
  // entre ESP32 y navegador
  // ==================================================

  webSocket.loop();

  // ==================================================
  // 3. ENVÍO PERIÓDICO DE TEMPERATURA
  // ==================================================
  // Cada segundo:
  // - Lee el LM35
  // - Calcula temperatura
  // - La manda al navegador
  // ==================================================

  if (millis() - ultimoEnvio >= intervalo) {

    ultimoEnvio = millis();

    // Leer temperatura actual
    float temperatura = leerTemperatura();

    // Mostrar en monitor serie
    Serial.print("Temperatura medida: ");
    Serial.print(temperatura, 1);
    Serial.println(" °C");

    // Convertir a texto
    String tempString = String(temperatura, 1);

    // Enviar a todos los navegadores conectados
    webSocket.broadcastTXT(tempString);
  }
}

// ======================================================
// FUNCIÓN PARA LEER TEMPERATURA DEL LM35
// ======================================================

float leerTemperatura() {

  long sumaLecturas = 0;

  // Cantidad de muestras para promediar
  const int muestras = 20;

  // ==================================================
  // PROMEDIADO DE LECTURAS
  // ==================================================
  // Se realizan varias lecturas para eliminar ruido
  // eléctrico y obtener un valor más estable
  // ==================================================

  for (int i = 0; i < muestras; i++) {

    sumaLecturas += analogRead(pinLM35);

    delay(5);
  }

  // Calcula promedio ADC
  float adcPromedio = (float)sumaLecturas / muestras;

  // ==================================================
  // CONVERSIÓN ADC -> VOLTAJE
  // ==================================================
  //
  // La ESP32 tiene resolución de 12 bits:
  //
  // 0  = 0V
  // 4095 = 3.3V
  //
  // Fórmula:
  //
  // voltaje = (lecturaADC × 3.3) / 4095
  //
  // ==================================================

  float voltaje = (adcPromedio * 3.3) / 4095.0;

  // ==================================================
  // CONVERSIÓN VOLTAJE -> TEMPERATURA
  // ==================================================
  //
  // El LM35 entrega:
  //
  // 10 mV por cada grado Celsius
  //
  // Ejemplos:
  //
  // 0.10V = 10°C
  // 0.25V = 25°C
  // 0.30V = 30°C
  //
  // Entonces:
  //
  // temperatura = voltaje × 100
  //
  // ==================================================

  float temperaturaC = voltaje * 100.0;

  return temperaturaC;
}

// ======================================================
// EVENTOS WEBSOCKET
// ======================================================
// Detecta cuando un dispositivo se conecta
// ======================================================

void webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {

  // Cuando un navegador se conecta
  if (type == WStype_CONNECTED) {

    IPAddress ip = webSocket.remoteIP(num);

    Serial.printf("Dispositivo [%u] conectado desde %s\n",
                  num,
                  ip.toString().c_str());
  }
}