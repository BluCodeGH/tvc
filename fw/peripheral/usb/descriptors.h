#pragma once
#include <stdint.h>

typedef struct __attribute__((packed)) {
    uint8_t requestType;
    uint8_t request;
    uint16_t value;
    uint16_t index;
    uint16_t length;
} packet_setup_t;

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t descriptorType;
    uint16_t bcdUSB;
    uint8_t deviceClass;
    uint8_t deviceSubClass;
    uint8_t deviceProtocol;
    uint8_t maxPacketSize;
    uint16_t vendor;
    uint16_t product;
    uint16_t device;
    uint8_t iManufacturer;
    uint8_t iProduct;
    uint8_t iSerialNumber;
    uint8_t numConfiguration;
} descriptor_device_t;
extern descriptor_device_t DESCRIPTOR_DEVICE;

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t type;
    uint16_t totalLength;
    uint8_t interfaces;
    uint8_t configurationID;
    uint8_t iConfiguration;
    uint8_t attributes;
    uint8_t maxPower;
} descriptor_config_t;

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t type;
    uint8_t interfaceID;
    uint8_t alternateID;
    uint8_t endpoints;
    uint8_t class;
    uint8_t subClass;
    uint8_t protocol;
    uint8_t iInterface;
} descriptor_interface_t;

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t type;
    uint8_t subtype;
    uint16_t cdcVersion;
} descriptor_func_header_t;

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t type;
    uint8_t subtype;
    uint8_t capabilities;
} descriptor_func_acm_t;

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t type;
    uint8_t subtype;
    uint8_t controlInterface;
    uint8_t subInterface;
} descriptor_func_union_t;

typedef struct __attribute__((packed)) {
    uint8_t length;
    uint8_t type;
    uint8_t address;
    uint8_t attributes;
    uint16_t maxPacketSize;
    uint8_t interval;
} descriptor_endpoint_t;

typedef struct __attribute__((packed)) {
    descriptor_config_t config;
    descriptor_interface_t interface_man;
    descriptor_func_header_t func_header;
    descriptor_func_acm_t func_acm;
    descriptor_func_union_t func_union;
    descriptor_endpoint_t endpoint_control;
    descriptor_interface_t interface_data;
    descriptor_endpoint_t endpoints[2];
} descriptor_buffer_t;
extern descriptor_buffer_t DESCRIPTOR_BUFFER;
