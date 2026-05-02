#include "CommunicationMessagesV2.h"

#include "cJSON.h"
#include <string.h>
#include <stdio.h>


/* ====== Callback domyślny (weak) ======
   Domyślnie wywołujemy kompatybilne MessageRequestAction(...) dla MT_Request.
   Dzięki temu nawet bez własnej implementacji otrzymasz zachowanie zbliżone do "starego" kodu. */
//__attribute__((weak))
//void Protocol_OnMessage(const Message *m)
//{
//    if (!m) return;
//    if (m->mt != MT_Request) return;
//    if (m->DestinationDevID != GetLocalDestinationDevID()) return;
//
//    int me = GetLocalDestinationDevID();
//    RequestFor code = m->u.request.code;
//
//    switch (code)
//    {
//
//		case ReqRelay1Status: {
//			int st = ReadRelay(1);
//			Message resp = {0};
//			resp.DeviceID = me;
//			resp.DestinationDevID = m->DeviceID;
//			resp.mt    = MT_RelayStatus;
//			resp.u.relay_status.relay  = 1;
//			resp.u.relay_status.status = st;
//			(void)SendMessage(&resp);
//		} break;
//
//		case ReqRelay2Status: {
//			int st = ReadRelay(2);
//			Message resp = {0};
//			resp.DeviceID = me;
//			resp.DestinationDevID = m->DeviceID;
//			resp.mt    = MT_RelayStatus;
//			resp.u.relay_status.relay  = 2;
//			resp.u.relay_status.status = st;
//			(void)SendMessage(&resp);
//		} break;
//
//		case ReqVolt: {
//			float v = ReadVoltage();
//			Message resp = MakeVolt(me, m->DeviceID, v, false);
//			(void)SendMessage(&resp);
//		} break;
//
//		case ReqTemperature: {
//			float t = ReadTemperature();
//			Message resp = MakeTemp(me, m->DeviceID, t, false);
//			(void)SendMessage(&resp);
//		} break;
//
//		case ReqHumidity: {
//			float h = ReadHumidity();
//			Message resp = MakeHum(me, m->DeviceID, h, false);
//			(void)SendMessage(&resp);
//		} break;
//
//		case ReqPressure: {
//			float p = ReadPressure();
//			Message resp = MakePres(me, m->DeviceID, p, false);
//			(void)SendMessage(&resp);
//		} break;
//
//		case ReqDeviceInformation: {
//			Message r = {0};
//			r.DeviceID = me;
//			r.DestinationDevID = m->DeviceID;
//			r.mt    = MT_DeviceInfo;
//			r.u.devinfo.msg_nr = 0;
//			r.u.devinfo.volt   = ReadVoltage();
//			r.u.devinfo.temp   = ReadTemperature();
//			r.u.devinfo.hum    = ReadHumidity();
//			r.u.devinfo.pres   = ReadPressure();
//			r.u.devinfo.alti   = ReadAltitude();
//			r.u.devinfo.r1s    = ReadRelay(1);
//			r.u.devinfo.r2s    = ReadRelay(2);
//			r.u.devinfo.engs   = ReadEngine();
//			(void)SendMessage(&r);
//		} break;
//
//		case ReqRunServoIgnition: {
//			int rc = MessageRequestAction(ReqRunServoIgnition);
//			int ok = (rc == 66) ? 1 : 0;
//			Message resp = {0};
//			resp.DeviceID = me;
//			resp.DestinationDevID = m->DeviceID;
//			resp.mt    = MT_CarStatus;
//			resp.u.car.status = ok;
//			(void)SendMessage(&resp);
//		} break;
//
//		default:
//			break;
//    }
//};


/* ====== Pakowanie ====== */
static void add_common_fields(cJSON *root, const Message *m)
{
    cJSON_AddNumberToObject(root, "DeviceID", m->DeviceID);
    cJSON_AddNumberToObject(root, "DestinationDevID", m->DestinationDevID);
    cJSON_AddNumberToObject(root, "mt",    (int)m->mt);
    if (m->flags.silent)
        cJSON_AddBoolToObject(root, "silent", 1);
}

int PackMessage(const Message* m, char *out_json, size_t out_cap)
{
    if (!m || !out_json || out_cap == 0) return -1;

    int ret = -1;
    cJSON *root = cJSON_CreateObject();
    if (!root) return -1;

    add_common_fields(root, m);

    switch (m->mt) {
        case MT_Volt:
            cJSON_AddNumberToObject(root, "Voltage", m->u.volt.value);
            break;
        case MT_Temperature:
            cJSON_AddNumberToObject(root, "Temperature", m->u.temp.value);
            break;
        case MT_Humidity:
            cJSON_AddNumberToObject(root, "Humidity", m->u.hum.value);
            break;
        case MT_Pressure:
            cJSON_AddNumberToObject(root, "Pressure", m->u.pres.value);
            break;
        case MT_RelayStatus:
            cJSON_AddNumberToObject(root, "Relay",  m->u.relay_status.relay);
            cJSON_AddNumberToObject(root, "Status", m->u.relay_status.status);
            break;
        case MT_RelaySet:
            cJSON_AddNumberToObject(root, "Relay", m->u.relay_set.relay);
            cJSON_AddNumberToObject(root, "Set",   m->u.relay_set.set);
            break;
        case MT_CarStatus:
            cJSON_AddNumberToObject(root, "CarStatus", m->u.car.status);
            break;
        case MT_Request:
            cJSON_AddNumberToObject(root, "RequestFor", (int)m->u.request.code);
            if (m->u.request.iarg) cJSON_AddNumberToObject(root, "IArg", m->u.request.iarg);
            if (m->u.request.farg != 0.0f) cJSON_AddNumberToObject(root, "FArg", m->u.request.farg);
            break;
        case MT_DeviceInfo:
            cJSON_AddNumberToObject(root, "MsgNr", m->u.devinfo.msg_nr);
            cJSON_AddNumberToObject(root, "Voltage", m->u.devinfo.volt);
            cJSON_AddNumberToObject(root, "Temperature", m->u.devinfo.temp);
            cJSON_AddNumberToObject(root, "Humidity", m->u.devinfo.hum);
            cJSON_AddNumberToObject(root, "Pressure", m->u.devinfo.pres);
            cJSON_AddNumberToObject(root, "Altitude", m->u.devinfo.alti);
            cJSON_AddNumberToObject(root, "Relay1Status", m->u.devinfo.r1s);
            cJSON_AddNumberToObject(root, "Relay2Status", m->u.devinfo.r2s);
            cJSON_AddNumberToObject(root, "EngineStatus", m->u.devinfo.engs);
            break;
        case MT_Confirmation:
        default:
            /* brak dodatkowych pól */
            break;
    }

    char *printed = cJSON_PrintUnformatted(root);
    if (printed) {
        /* BEZPIECZNIE – kopiujemy jako tekst */
        int n = snprintf(out_json, out_cap, "%s", printed);
        if (n >= 0 && (size_t)n < out_cap) ret = n;
        cJSON_free(printed);
    }

    cJSON_Delete(root);
    return ret; /* długość JSON lub -1 */
}

/* ====== Rozpakowanie ====== */
static int get_int(const cJSON *obj, const char *key, int *out)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (it && cJSON_IsNumber(it)) { *out = it->valueint; return 1; }
    return 0;
}
static int get_float(const cJSON *obj, const char *key, float *out)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (it && (cJSON_IsNumber(it))) { *out = (float)it->valuedouble; return 1; }
    return 0;
}
static int get_bool(const cJSON *obj, const char *key, bool *out)
{
    const cJSON *it = cJSON_GetObjectItemCaseSensitive(obj, key);
    if (it && cJSON_IsBool(it)) { *out = cJSON_IsTrue(it); return 1; }
    return 0;
}

bool UnpackMessage(const char *json_in, Message *out)
{
    if (!json_in || !out) return false;

    bool ok = false;
    cJSON *root = cJSON_Parse(json_in);
    if (!root) return false;

    memset(out, 0, sizeof(*out));
    int mt = -1;

    if (!get_int(root, "DeviceID", &out->DeviceID)) goto done;
    if (!get_int(root, "DestinationDevID", &out->DestinationDevID)) goto done;
    if (!get_int(root, "mt",    &mt))          goto done;
    out->mt = (MessageType)mt;

    bool silent = false;
    if (get_bool(root, "silent", &silent)) out->flags.silent = silent ? 1 : 0;

    switch (out->mt) {
        case MT_Volt:        get_float(root, "Voltage", &out->u.volt.value); break;
        case MT_Temperature: get_float(root, "Temperature", &out->u.temp.value); break;
        case MT_Humidity:    get_float(root, "Humidity", &out->u.hum.value); break;
        case MT_Pressure:    get_float(root, "Pressure", &out->u.pres.value); break;

        case MT_RelayStatus:
            get_int(root, "Relay",  &out->u.relay_status.relay);
            get_int(root, "Status", &out->u.relay_status.status);
            break;

        case MT_RelaySet:
            get_int(root, "Relay", &out->u.relay_set.relay);
            get_int(root, "Set",   &out->u.relay_set.set);
            break;

        case MT_CarStatus:
            get_int(root, "CarStatus", &out->u.car.status);
            break;

        case MT_Request: {
            int code = 0; get_int(root, "RequestFor", &code);
            out->u.request.code = (RequestFor)code;
            get_int(root, "IArg", &out->u.request.iarg);
            float ftmp = 0.f; if (get_float(root, "FArg", &ftmp)) out->u.request.farg = ftmp;
        } break;

        case MT_DeviceInfo:
            get_int(root, "MsgNr", &out->u.devinfo.msg_nr);
            get_float(root, "Voltage", &out->u.devinfo.volt);
            get_float(root, "Temperature", &out->u.devinfo.temp);
            get_float(root, "Humidity", &out->u.devinfo.hum);
            get_float(root, "Pressure", &out->u.devinfo.pres);
            get_float(root, "Altitude", &out->u.devinfo.alti);
            get_int(root, "Relay1Status", &out->u.devinfo.r1s);
            get_int(root, "Relay2Status", &out->u.devinfo.r2s);
            get_int(root, "EngineStatus", &out->u.devinfo.engs);
            break;

        case MT_Confirmation:
        default:
            /* brak dodatkowych pól */
            break;
    }

    ok = true;

done:
    cJSON_Delete(root);
    //if (ok) Protocol_OnMessage(out);
    return ok;
}

/* ====== Wysyłka ====== */
int SendMessage(const Message* m)
{
    char buf[MSG_JSON_MAX];
    int len = PackMessage(m, buf, sizeof(buf));
    if (len <= 0) return -1;

    /* opcjonalnie zakończ linią \r\n, jeśli twój transport tego wymaga */
    /* return Transport_Send((const uint8_t*)buf, len); */

    /* przykład z CRLF */
    char line[MSG_JSON_MAX + 2];
    if ((size_t)len + 2 <= sizeof(line)) {
        memcpy(line, buf, (size_t)len);
        line[len]   = '\r';
        line[len+1] = '\n';
        return Transport_Send((const uint8_t*)line, len+2);
    } else {
        return Transport_Send((const uint8_t*)buf, len);
    }
}

/* ====== Akcja żądania (kompatybilnie) ====== */
//int MessageRequestAction(RequestFor request)
//{
//    switch (request) {
//    case ReqRunServoIgnition: {
//        PowerStepDownConverter(1);
//        DelayUS(10000);
//        PowerCarKey(1);
//        StartStopButtonInMyCar();
//        DelayUS(1000);
//
//        int ok, retcode;
//        if (ReadVoltageFromADC(3.3f) > 4.0f) { ok = 1; retcode = 66; }
//        else                                 { ok = 0; retcode = 67; }
//
//        DelayUS(100);
//        PowerStepDownConverter(0);
//        return retcode;
//    }
//    default:
//        return 0;
//    }
//}
