#ifndef COMMUNICATION_MESSAGES_H
#define COMMUNICATION_MESSAGES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ====== KONFIG ====== */
#ifndef MSG_JSON_MAX
#define MSG_JSON_MAX  128   /* maks. rozmiar zserializowanego JSON-a */
#endif



/* ====== Typ wiadomości ====== */
typedef enum {
    MT_Confirmation    = 0,
    MT_Volt            = 1,
    MT_Temperature     = 2,
    MT_Humidity        = 3,
    MT_RelayStatus     = 4,
    MT_RelaySet        = 5,
    MT_CarStatus       = 6,
    /* 7 wolne */
    MT_Request         = 8,
    MT_DeviceInfo      = 9,
    MT_Pressure        = 10  /* prosty odczyt ciśnienia */
} MessageType;

/* ====== Kody zapytań (RequestFor) ====== */
typedef enum {
    ReqNone = 0,
    ReqDeviceInformation = 1,
    ReqVolt               = 2,
    ReqRelay1Status       = 3,
    ReqRelay2Status       = 4,
    ReqTemperature        = 5,
    ReqHumidity           = 6,
    ReqPressure           = 7,
    ReqRunServoIgnition   = 8  /* zachowane zgodnie z Twoim protokołem */
} RequestFor;

/* ====== Flagi wiadomości ====== */
typedef struct {
    uint8_t silent  : 1;  /* 1 = nie oczekuj odpowiedzi / tryb „cichy” */
    uint8_t reserved: 7;
} MsgFlags;

/* ====== „Koperta” + ładunek (union) ====== */
typedef struct {
    int           DeviceID;     /* nadawca */
    int           DestinationDevID;     /* adresat (destination) */
    MessageType   mt;
    MsgFlags      flags;
    union {
        struct { float value; } volt;
        struct { float value; } temp;
        struct { float value; } hum;
        struct { float value; } pres;               /* Pressure */

        struct { int relay; int status; } relay_status;
        struct { int relay; int set;    } relay_set;

        struct {
            RequestFor code;
            int        iarg;   /* opcjonalny argument całkowity (np. nr przekaźnika lub komenda) */
            float      farg;   /* opcjonalny argument float */
        } request;

        struct {
            int   msg_nr;
            float volt, temp, hum, pres, alti;
            int   r1s, r2s, engs;
        } devinfo;

        struct { int status; } car;
    } u;
} Message;

/* ====== API pakowania/rozpakowania/wysyłki ====== */
int  PackMessage   (const Message* m, char *out_json, size_t out_cap);
bool UnpackMessage (const char *json_in, Message *out);
int  SendMessage   (const Message* m);

/* ====== Akcja żądania (kompatybilnie) ====== */
int MessageRequestAction(RequestFor request);

/* ====== Hooki (możesz zaimplementować u siebie) ====== */

/* transport surowych danych */
//__attribute__((weak))
//int Transport_Send(const uint8_t *data, int len);

/* identyfikator lokalnego urządzenia (adresata) */
//__attribute__((weak))
//int GetLocalDestinationDevID(void);

/* odczyty */

/* ====== Pomocnicze konstruktory (opcjonalne) ====== */
static inline Message MakeVolt(int src, int dst, float value, bool silent){
    Message m = { .DeviceID=src, .DestinationDevID=dst, .mt=MT_Volt };
    m.u.volt.value = value; m.flags.silent = silent ? 1 : 0; return m;
}
static inline Message MakeTemp(int src, int dst, float value, bool silent){
    Message m = { .DeviceID=src, .DestinationDevID=dst, .mt=MT_Temperature };
    m.u.temp.value = value; m.flags.silent = silent ? 1 : 0; return m;
}
static inline Message MakeHum(int src, int dst, float value, bool silent){
    Message m = { .DeviceID=src, .DestinationDevID=dst, .mt=MT_Humidity };
    m.u.hum.value = value; m.flags.silent = silent ? 1 : 0; return m;
}
static inline Message MakePres(int src, int dst, float value, bool silent){
    Message m = { .DeviceID=src, .DestinationDevID=dst, .mt=MT_Pressure };
    m.u.pres.value = value; m.flags.silent = silent ? 1 : 0; return m;
}
static inline Message MakeReq(int src, int dst, RequestFor code, int iarg){
    Message m = { .DeviceID=src, .DestinationDevID=dst, .mt=MT_Request };
    m.u.request.code = code; m.u.request.iarg = iarg; m.u.request.farg = 0.f; return m;
}
static inline Message MakeRelaySet(int src, int dst, int relay, int set){
    Message m = { .DeviceID=src, .DestinationDevID=dst, .mt=MT_RelaySet };
    m.u.relay_set.relay = relay; m.u.relay_set.set = set; return m;
}

#endif /* COMMUNICATION_MESSAGES_H */
