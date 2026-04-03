#include "uds_handler.h"
#include "logger.h"
#include <string.h>

UDSResponse uds_handle_request(const UDSRequest* req, VehicleDataContext* vehicle_data) {
    UDSResponse resp;
    memset(&resp, 0, sizeof(resp));
    resp.service_id = req->service_id | 0x40; // Positive response SID = request SID + 0x40
    resp.response_code = 0;
    
    VehicleData data = vehicle_data_read(vehicle_data);
    
    switch (req->service_id) {
        case UDS_SID_DIAGNOSTIC_SESSION_CONTROL:
            LOG_INFO("Diagnostic session control: %d", req->sub_function);
            // Default session
            break;
            
        case UDS_SID_READ_DATA_BY_ID:
            if (req->data_len >= 2) {
                uint16_t did = (req->data[0] << 8) | req->data[1];
                switch (did) {
                    case 0xF190: // Vehicle speed
                        resp.data[0] = (uint8_t)(data.speed);
                        resp.data_len = 1;
                        break;
                    case 0xF191: // Engine temperature
                        resp.data[0] = (uint8_t)(data.engine_temp);
                        resp.data_len = 1;
                        break;
                    case 0xF192: // RPM
                        resp.data[0] = (data.rpm >> 8) & 0xFF;
                        resp.data[1] = data.rpm & 0xFF;
                        resp.data_len = 2;
                        break;
                    default:
                        resp.response_code = UDS_NRC_REQUEST_OUT_OF_RANGE;
                        break;
                }
            } else {
                resp.response_code = UDS_NRC_REQUEST_OUT_OF_RANGE;
            }
            break;
            
        case UDS_SID_READ_DTC_INFO:
            LOG_INFO("Read DTC info request");
            resp.data[0] = data.diagnostic_code_count;
            for (int i = 0; i < data.diagnostic_code_count && i < 10; i++) {
                resp.data[1 + i*4] = (data.diagnostic_codes[i] >> 24) & 0xFF;
                resp.data[2 + i*4] = (data.diagnostic_codes[i] >> 16) & 0xFF;
                resp.data[3 + i*4] = (data.diagnostic_codes[i] >> 8) & 0xFF;
                resp.data[4 + i*4] = data.diagnostic_codes[i] & 0xFF;
            }
            resp.data_len = 1 + data.diagnostic_code_count * 4;
            break;
            
        case UDS_SID_CLEAR_DTC_INFO:
            LOG_INFO("Clear DTC info request");
            // Clear DTCs
            vehicle_data_add_dtc(vehicle_data, 0); // This would be a clear function
            break;
            
        default:
            LOG_WARN("Unsupported UDS service: 0x%02X", req->service_id);
            resp.service_id = 0x7F; // Negative response
            resp.response_code = UDS_NRC_SERVICE_NOT_SUPPORTED;
            break;
    }
    
    return resp;
}

void uds_encode_response(const UDSResponse* resp, uint8_t* buffer, int* len) {
    if (!resp || !buffer || !len) return;
    
    if (resp->response_code != 0) {
        // Negative response
        buffer[0] = 0x7F;
        buffer[1] = resp->service_id - 0x40;
        buffer[2] = resp->response_code;
        *len = 3;
    } else {
        // Positive response
        buffer[0] = resp->service_id;
        if (resp->data_len > 0) {
            memcpy(buffer + 1, resp->data, resp->data_len);
            *len = 1 + resp->data_len;
        } else {
            *len = 1;
        }
    }
}