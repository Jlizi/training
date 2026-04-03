#ifndef DIAGNOSTIC_UDS_HANDLER_H
#define DIAGNOSTIC_UDS_HANDLER_H

#include "common.h"
#include "vehicle_data.h"
// UDS Service IDs
#define UDS_SID_DIAGNOSTIC_SESSION_CONTROL  0x10
#define UDS_SID_ECU_RESET                   0x11
#define UDS_SID_READ_DATA_BY_ID             0x22
#define UDS_SID_READ_DTC_INFO               0x19
#define UDS_SID_CLEAR_DTC_INFO              0x14

// UDS Negative Response Codes
#define UDS_NRC_SERVICE_NOT_SUPPORTED       0x11
#define UDS_NRC_SUB_FUNCTION_NOT_SUPPORTED  0x12
#define UDS_NRC_CONDITIONS_NOT_CORRECT      0x22
#define UDS_NRC_REQUEST_OUT_OF_RANGE        0x31

typedef struct {
    uint8_t service_id;
    uint8_t sub_function;
    uint8_t data[256];
    int data_len;
} UDSRequest;

typedef struct {
    uint8_t service_id;
    uint8_t response_code;
    uint8_t data[256];
    int data_len;
} UDSResponse;

// UDS handler functions
UDSResponse uds_handle_request(const UDSRequest* req, VehicleDataContext* vehicle_data);
void uds_encode_response(const UDSResponse* resp, uint8_t* buffer, int* len);

#endif // DIAGNOSTIC_UDS_HANDLER_H