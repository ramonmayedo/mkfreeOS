#ifndef ITEXTPARSER_H
#define ITEXTPARSER_H

//Interfaz de parser de stream de texto. Consume bytes uno a uno; muta a
//traves de un target inyectado en el constructor de la implementacion
//concreta (patron strategy). Consumers pueden intercambiar el parser en
//runtime: AnsiParser, PlainTextParser, VT100Parser, etc.
class ITextParser {
public:
    virtual ~ITextParser() {}
    virtual void feed(char c) = 0;
    virtual void reset() = 0;
};

#endif
