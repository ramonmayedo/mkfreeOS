#include "DeviceInfoObject.h"
#include "JsonInfoSerializer.h"
//#include "../../libs/json/JsonWriter.h"   // → core/device/info/
#include "../../../libs/json/JsonWriter.h"

DeviceInfoObject::DeviceInfoObject(IDeviceInfo* info)
    : root_(new DeviceInfoRoot(info)), offset_(0), length_(0), generated_(false) {}

DeviceInfoObject::~DeviceInfoObject() {
    delete root_;
}

void DeviceInfoObject::generate() {
    JsonWriter writer(json_, sizeof(json_));
    JsonInfoSerializer::serialize(root_, writer);
    length_    = writer.length();
    generated_ = true;
}

int DeviceInfoObject::read(void* buffer, u32 size) {
    if (!generated_) generate();
    u32 remain = length_ - offset_;
    if (!remain) return 0;
    u32 n = remain < size ? remain : size;
    char* dst = (char*) buffer;
    for (u32 i = 0; i < n; i++) dst[i] = json_[offset_ + i];
    offset_ += n;
    return (int) n;
}

int DeviceInfoObject::getSize() {
    if (!generated_) generate();
    return (int) length_;
}
