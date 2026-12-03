#include <DHT.h>

#define BROCHE_DHT 4  
DHT dht(BROCHE_DHT, DHT11);

void setup() {
  Serial.begin(115200);   
  dht.begin();
}

void loop() {
  float t = dht.readTemperature();        
  if (isnan(t)) Serial.println("ERR");    
  else Serial.println(t, 1);             
  delay(2000);                            
}
