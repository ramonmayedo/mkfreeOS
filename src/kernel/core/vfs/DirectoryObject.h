#ifndef DIRECTORYOBJECT_H
#define DIRECTORYOBJECT_H
#include "../../contracts/object/IProcessHandleObject.h"
#include "../object/handleids.h"
#include "IDirectoryObject.h"
#include "../../libs/collections/List.h"

struct FileEntry;

//Directorio sintetico backed por una lista in-memory de entries. Contrapartida
//de File/FsDirectoryObject (que van contra un IFileSystem montado) para
//namespaces que no tienen un FS detras: device manager, system aliases, etc.
//
//Implementa IDirectoryObject (readDir, rewind) — no expone estas ops en el
//base IProcessHandleObject. El dispatcher las obtiene via
//queryInterface(IID_HANDLE_DIRECTORY).
class DirectoryObject : public IProcessHandleObject,
                        public IDirectoryObject {
public:
    DirectoryObject();
    ~DirectoryObject() override;
    void addEntry(const char* name, int typeFile);
    bool hasEntry(const char* name);   //helper para de-duplicar

    //IDirectoryObject
    bool readDir(FileEntry* out) override;
    bool rewind()                override;

    //IProcessHandleObject
    void* queryInterface(u32 iid) override {
        if (iid == IID_HANDLE_DIRECTORY)
            return static_cast<IDirectoryObject*>(this);
        return nullptr;
    }
    const char* typeName() const override { return "directory"; }

private:
    struct DirEntry {
        char name[255];
        int  typeFile;
    };
    List<DirEntry*> entries;
    int cursor;
};

#endif
