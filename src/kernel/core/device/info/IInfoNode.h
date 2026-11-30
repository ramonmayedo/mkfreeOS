#pragma once

class IInfoNode {
public:
    virtual const char* name()                                      = 0;
    virtual u32         propertyCount()                             = 0;
    virtual bool        getProperty(u32 index,
                                    const char*& key,
                                    const char*& value)             = 0;
    virtual u32         childCount()                                = 0;
    virtual IInfoNode*  child(u32 index)                            = 0;
    virtual ~IInfoNode() {}
};
