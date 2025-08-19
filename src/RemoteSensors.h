#ifndef _REMOTE_SENSORS_H_
#define _REMOTE_SENSORS_H_

#include <Arduino.h>
#include <time.h>
// struct packet {
//   uint8_t sensorId;
//   uint8_t packetId;
//   uint8_t packetNum;
//   uint8_t packetType;//1 -temp&hum,0 error
//   uint16_t vcc;
//   int16_t temperature;
//   int16_t humidity;
// };

struct PacketBasic { //32 + 16bits - 6B
  uint8_t sensorId;
  uint8_t packetId;
  uint8_t packetNum; //1-3
  uint8_t packetType;//1 -temp&hum,0 error
  uint16_t vcc;
};

//TODO:
// remove speedMin
// speed* -> uint8_t
struct PacketWind : PacketBasic { // 3 x 32bits 12B
  int16_t speedAvg;
  int16_t speedMax;
  int16_t speedMaxDir;
  int16_t directionAvg;
  uint16_t rain;
};

struct PacketTemp : PacketBasic { //32 bits - 4B
  int16_t temperature;
  int16_t humidity;
};


struct PacketLight : PacketBasic {   // 2x8 + 3x16 - 8B
  uint8_t uvIndex;
  uint16_t visible;
  uint16_t ir;
  uint16_t intensity;
  uint8_t chargingTime;
};

struct PacketAlarm : PacketBasic { // 32 + 8 bits
  uint16_t alarmIdHi;
  uint16_t alarmIdLo;
};

struct PacketAnalog : PacketBasic { // 32 + 4 bits
  uint16_t value;
};

enum  PacketTypes {
  PacketTypeError = 0,
  PacketTypeDHT,
  PacketTypeBME280,
  PacketTypeWind,
  PacketTypeBMP180,
  PacketTypeSHT31,
  PacketTypeDS18B20,
  PacketTypeLight,
  PacketTypeAlarm,
  PacketTypeAnalog,
  PacketTypeLast
};

struct sensor {
  PacketBasic *packet;
  bool  refreshed;
  time_t time;
  uint8_t missed;
};

extern const uint8_t MaxSensorType;
extern const char * RemoteSensorTypes[];

void printPacket(PacketBasic *data);
int packetToString(sensor *data, char *buff, int maxLen);
int packetToJson(sensor *data, char *buff, int maxLen);
String windDirString(int16_t dir);




#endif //_REMOTE_SENSORS_H_
