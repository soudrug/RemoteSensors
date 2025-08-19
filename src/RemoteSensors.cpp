
#include "RemoteSensors.h"
#include <arduino-commons.h>

const uint8_t MaxSensorType = PacketTypeLast;
const char *RemoteSensorTypes[] = {"Error","DHT22","BME280", "Wind&Rain", "BME180", "SHT31", "DS18B20", "Light", "Alarm", "Analog"};

void printPacket(PacketBasic *data) {
   Serial.print(F("Sensor Id: "));
   Serial.print(data->sensorId);
   Serial.print(F(", packetId: "));
   Serial.print(data->packetId); 
   Serial.print(F(", packetNum: "));
   Serial.print(data->packetNum); 
   Serial.print(F(", packetType: "));
   Serial.print(data->packetType);
   if(data->packetType < MaxSensorType) {
     Serial.print(F(" - "));
     Serial.print(RemoteSensorTypes[data->packetType]);
   }
   Serial.print(F(", vcc: "));
   Serial.print(data->vcc/1000.0);
   switch(data->packetType) {
      case PacketTypeWind: {
        PacketWind *wdata = (PacketWind *)data;
        Serial.print(F(", windspeedAvg: "));
        Serial.print(wdata->speedAvg);
        Serial.print(F(", windspeedMax: "));
        Serial.print(wdata->speedMax);
        Serial.print(F(", windspeedMaxDir: "));
        Serial.print(wdata->speedMaxDir);
        Serial.print(F(", winddirectionAvg: "));
        Serial.print(wdata->directionAvg);
        Serial.print(F(", rain: "));
        Serial.print(wdata->rain);
      }
       break;
     case PacketTypeError: 
     case PacketTypeDHT:
     case PacketTypeBME280:
     case PacketTypeDS18B20:
     case PacketTypeSHT31: {
        PacketTemp *pdata = (PacketTemp *)data;
         Serial.print(F(", temp: "));
         Serial.print(pdata->temperature/10.0);
         Serial.print(F(", hum: "));
         Serial.print(pdata->humidity/10.0); 
     };
      break; 
    case PacketTypeAlarm: {
        PacketAlarm *adata = (PacketAlarm *)data;
        auto count = adata->alarmIdHi>>8;
        uint32_t id = ((uint32_t)(adata->alarmIdHi&0xFF))<<16 | adata->alarmIdLo;
        Serial.print(F(", alarmId: "));
        Serial.print(id, HEX); 
        Serial.print(F(", count: "));
        Serial.print(count);
        break;
    }
    case PacketTypeAnalog: {
        PacketAnalog *adata = (PacketAnalog *)data;
        Serial.print(F(", value: "));
        Serial.print(adata->value);
        break;
    }
     default:
      Serial.print(F(", uknown packetType: "));
      Serial.print(data->packetType);
   }
   Serial.println();
}

int packetToString(sensor *data, char *buff, int maxLen) {
  int n = snprintf_P(buff, maxLen, PSTR("%2d: "), data->packet->sensorId);
  if(data->packet->packetType == PacketTypes::PacketTypeWind) {
    PacketWind *pw = (PacketWind *)data->packet;
    n += snprintf_P(buff+n, maxLen-n, PSTR("%3dkm/h %s, %3dkm/h %s, "), pw->speedAvg/10, windDirString(pw->directionAvg).c_str(),
    pw->speedMax/10, windDirString(pw->speedMaxDir).c_str());
  } else if(data->packet->packetType == PacketTypes::PacketTypeAnalog) {
    PacketAnalog *pa = (PacketAnalog *)data->packet;
    n += snprintf_P(buff+n, maxLen-n, PSTR("%d, "), pa->value);
  } else {
    PacketTemp *pt = (PacketTemp *)data->packet;
    if(data->packet->packetType == PacketTypes::PacketTypeError) {
      n += snprintf_P(buff+n, maxLen-n, PSTR("err: %d, "), pt->temperature);
    } else {
      n += snprintf_P(buff+n, maxLen-n, PSTR("%3.1f°C  %2d%%, "), pt->temperature/10.0, pt->humidity/10);
    }
  } 
  n += snprintf_P(buff+n, maxLen-n, PSTR("%1.1fV"), data->packet->vcc/1000.0);
  uint32_t diff = time(nullptr) - data->time;
  if(diff) {
    String dur = getDuration(diff*1000, true);
    n += snprintf_P(buff+n, maxLen-n, PSTR(" %s"), dur.c_str());
  }
  if(data->missed) {
    n += snprintf_P(buff+n, maxLen-n, PSTR(" (%d)"), data->missed);
  }
  return n;
}

int packetToJson(sensor *data, char *buff, int maxLen) {
  int n = snprintf_P(buff, maxLen, PSTR("{\"id\":%d,"), data->packet->sensorId);
  n += snprintf_P(buff+n, maxLen-n, PSTR("\"type\":%d,"), data->packet->packetType);
  if(data->packet->packetType == PacketTypes::PacketTypeWind) {
    PacketWind *pw = (PacketWind *)data->packet;
    n += snprintf_P(buff+n, maxLen-n, PSTR("\"speedAvg\":%d,\"dirAvg\":%d,\"speedMax\":%d,\"dirMax\":%d, "), pw->speedAvg/10, pw->directionAvg,
    pw->speedMax/10, pw->speedMaxDir);
  } else if(data->packet->packetType == PacketTypes::PacketTypeAnalog) {
    PacketAnalog *pa = (PacketAnalog *)data->packet;
    n += snprintf_P(buff+n, maxLen-n, PSTR("\"value\":%d,"), pa->value);
  } else {
    PacketTemp *pt = (PacketTemp *)data->packet;
    if(data->packet->packetType == PacketTypes::PacketTypeError) {
      n += snprintf_P(buff+n, maxLen-n, PSTR("\"err\":%d,"), pt->temperature);
    } else {
      n += snprintf_P(buff+n, maxLen-n, PSTR("\"temp\":%.1f,\"hum\":%d,"), pt->temperature/10.0, pt->humidity/10);
    }
  } 
  n += snprintf_P(buff+n, maxLen-n, PSTR("\"batt\":%.1f"), data->packet->vcc/1000.0);
  uint32_t diff = time(nullptr) - data->time;
  n += snprintf_P(buff+n, maxLen-n, PSTR(",\"updated\":%d"), diff);
  n += snprintf_P(buff+n, maxLen-n, PSTR("}"));
  return n;
}

String windDirString(int16_t dir) {
  String sDir = F("N/A");
  if (dir > 349 && dir <= 11) {
    sDir = F("S");
  } else if (dir > 11 && dir <= 38) {
    sDir = F("SSV");
  } else if (dir > 38 && dir <= 56) {
    sDir = F("SV");
  } else if (dir > 56 && dir <= 79) {
    sDir = F("VVS");
  } else if (dir > 79 && dir <= 101) {
    sDir = F("V");
  }  else if (dir > 101 && dir <= 124) {
    sDir = F("VVJ");
  } else if (dir > 124 && dir <= 146) {
    sDir = F("JV");
  } else if (dir > 146 && dir <= 169) {
    sDir = F("JJV");
  } else if (dir > 169 && dir <= 191) {
    sDir = F("J");
  } else if (dir > 191 && dir <= 214) {
    sDir = F("JJZ");
  } else if (dir > 214 && dir <= 236) {
    sDir = F("JZ");
  } else if (dir > 236 && dir <= 259) {
    sDir = F("ZZJ");
  } else if (dir > 259 && dir <= 281) {
    sDir = F("Z");
  } else if (dir > 281 && dir <= 304) {
    sDir = F("ZZS");
  } else if (dir > 304 && dir <= 327) {
    sDir = F("SZ");
  }  else if (dir > 327 && dir <= 349) {
    sDir = F("SSZ");
  }
  return sDir; 
}
