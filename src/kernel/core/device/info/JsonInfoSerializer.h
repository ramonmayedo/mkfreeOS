#pragma once
#include "IInfoNode.h"
//#include "../../libs/json/JsonWriter.h"   // → core/device/info/
#include "../../../libs/json/JsonWriter.h"

class JsonInfoSerializer {
public:
    static void serialize(IInfoNode* node, JsonWriter& json) {
        if (!node) return;

        json.beginObject();

        for (u32 i = 0; i < node->propertyCount(); i++) {
            const char* key; const char* value;
            if (node->getProperty(i, key, value))
                json.string(key, value);
        }

        for (u32 i = 0; i < node->childCount(); i++) {
            IInfoNode* ch = node->child(i);
            if (ch) {
                json.key(ch->name());
                serialize(ch, json);
            }
        }

        json.endObject();
    }
};
