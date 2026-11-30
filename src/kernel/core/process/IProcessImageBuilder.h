#ifndef IPROCESSIMAGEBUILDER_H
#define IPROCESSIMAGEBUILDER_H

class IProcessImage;

class IProcessImageBuilder {
public:
    virtual ~IProcessImageBuilder() {}
    //Retorna 0 si la fuente es invalida (ej. ELF con magic malo).
    virtual IProcessImage* build() = 0;
};

#endif
