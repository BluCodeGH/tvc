#include "descriptors.h"

descriptor_device_t DESCRIPTOR_DEVICE = {
    .length = 18,
    .descriptorType = 1,
    .bcdUSB = 0x0200,
    .deviceClass = 0x2,
    .deviceSubClass = 0,
    .deviceProtocol = 0,
    .maxPacketSize = 64,
    .vendor = 0x0483,
    .product = 0x5740,
    .device = 0,
    .iManufacturer = 0,
    .iProduct = 0,
    .iSerialNumber = 0,
    .numConfiguration = 1,
};

descriptor_buffer_t DESCRIPTOR_BUFFER = {
    .config = {
        .length = 9,
        .type = 0x02,
        .totalLength = sizeof(descriptor_buffer_t),
        .interfaces = 2,
        .configurationID = 1,
        .iConfiguration = 0,
        .attributes = 0x80,
        .maxPower = 50,
    },
    .interface_man = {
        .length = 9,
        .type = 0x04,
        .interfaceID = 0,
        .alternateID = 0,
        .endpoints = 1,
        .class = 0x02, // CDC control
        .subClass = 0x02, // ACM
        .protocol = 0x01, // ACM v.250
        .iInterface = 0,
    },
    .func_header = {
        .length = 5,
        .type = 0x24, // belongs to interface
        .subtype = 0, // header
        .cdcVersion = 0x0110, // v1.1
    },
    .func_acm = {
        .length = 4,
        .type = 0x24,
        .subtype = 0x2, // ACM descriptor
        .capabilities = 0x2, // COM port
    },
    .func_union = {
        .length = 5,
        .type = 0x24,
        .subtype = 0x6, // union
        .controlInterface = 0, // this interface ID
        .subInterface = 1, // data interface ID
    },
    .endpoint_control = {
        .length = 7,
        .type = 0x05,
        .address = 0x81, // endpoint 1 IN
        .maxPacketSize = 64,
        .attributes = 0x03, // interrupt endpoint
        .interval = 0xFF,
    },
    .interface_data = {
        .length = 9,
        .type = 0x04,
        .interfaceID = 1,
        .alternateID = 0,
        .endpoints = 2,
        .class = 0x0A, // CDC data
        .subClass = 0,
        .protocol = 0,
        .iInterface = 0,
    },
    .endpoints = {
        {
            .length = 7,
            .type = 0x05,
            .address = 0x82, // endpoint 2 IN
            .maxPacketSize = 64,
            .attributes = 0x02, // bulk endpoint
            .interval = 0,
        },
        {
            .length = 7,
            .type = 0x05,
            .address = 0x02, // endpoint 2 OUT
            .maxPacketSize = 64,
            .attributes = 0x02, // bulk endpoint
            .interval = 0,
        },
    },
};
