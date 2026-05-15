#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h> // Librería para interpretar la respuesta web
#include "secrets.h" // Archivo con tus credenciales (¡No lo subas a GitHub!)

// 1. Tus credenciales de red
// ======================================================================================================
// Crear un copia del archivo "include\secrets.h.example" y llamarlo "include\secrets.h"
// y luego llenarlo con los datos reales.
// ======================================================================================================
const char* ssid = SECRET_SSID;
const char* password = SECRET_PASS;

// 2. La dirección web (URL) del servicio que vamos a consumir
// Esta URL pide el clima actual usando coordenadas.
const char* serverUrl = "https://api.open-meteo.com/v1/forecast?latitude=13.84&longitude=-88.84&current_weather=true";

// Variable para no saturar el servidor (consultaremos cada 10 segundos)
unsigned long ultimoTiempo = 0;
unsigned long retardo = 10000; 

void setup() {
  Serial.begin(115200);
  
  // Conexión Wi-Fi (Etapas que vimos anteriormente)
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  
  Serial.print("Conectando al Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n¡Conectado! IP: " + WiFi.localIP().toString());
}

void loop() {
  // Verificamos que sigamos conectados y que hayan pasado 10 segundos
  if ((WiFi.status() == WL_CONNECTED) && ((millis() - ultimoTiempo) > retardo)) {
    
    HTTPClient http;
    
    // 3. Iniciamos la petición a la URL
    Serial.println("Consultando el clima de internet...");
    http.begin(serverUrl);
    
    // 4. Ejecutamos el método GET (Esto es lo que bloquea momentáneamente)
    int httpResponseCode = http.GET();
    
    // 5. Evaluamos la respuesta
    if (httpResponseCode > 0) { // Un código mayor a 0 significa que hubo conexión
      Serial.print("Código de respuesta HTTP: ");
      Serial.println(httpResponseCode); // El código 200 significa "Todo OK"
      
      if (httpResponseCode == 200) {
        // Obtenemos el texto plano de la respuesta
        String respuesta = http.getString();
        
        // 6. Magia con ArduinoJson para extraer solo la temperatura
        // Creamos un documento JSON en la memoria del ESP32
        JsonDocument doc; 
        
        // Convertimos el texto gigante en un objeto ordenado
        DeserializationError error = deserializeJson(doc, respuesta);
        
        if (!error) {
          // Navegamos por el JSON como si fueran carpetas para sacar el dato
          float temperatura = doc["current_weather"]["temperature"];
          float viento = doc["current_weather"]["windspeed"];
          
          Serial.print("🌡️ Temperatura actual: ");
          Serial.print(temperatura);
          Serial.println(" °C");
          
          Serial.print("💨 Velocidad del viento: ");
          Serial.print(viento);
          Serial.println(" km/h");
          Serial.println("---------------------------------");
        } else {
          Serial.print("Error al leer el JSON: ");
          Serial.println(error.c_str());
        }
      }
    } else {
      Serial.print("Error en la petición web. Código de error interno: ");
      Serial.println(httpResponseCode);
    }
    
    // 7. Liberamos los recursos (¡Muy importante para no llenar la RAM!)
    http.end(); 
    
    // Actualizamos el cronómetro
    ultimoTiempo = millis();
  }
}

