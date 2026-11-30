#ifndef MKFREE_COMMANDS_H
#define MKFREE_COMMANDS_H

//===== Fase 3: csCommandObject (ioctl-style) ================================
//Wire generico para operaciones sobre objetos ya creados. Sustituye a
//csSetOpacity/csSetCaption/csSetIconPath/csResizeWindow/csResizeCommit/
//csShowWindows. Fire-and-forget uniforme.
//
//Layout wire:
//  mkfree_msg { csCommandObject, p1=handle, p2=payloadSize }
//  payload contiguo = WindowCommandHeader { opcode } + opcode-specific data
//
//El opcode determina el shape de los bytes posteriores a WindowCommandHeader.
//
//Este archivo agrupa todos los opcodes de csCommandObject (window, clipboard,
//debug, ...). El envelope (mkfree_msg) y el lifecycle (csCreateObject / eObjectType)
//viven en mkfreewire.h.
#include "mkfreewire.h"

//===== Window opcodes =======================================================
enum eWindowOpcode {
    WINDOW_SHOW         = 1,   //sin payload
    WINDOW_RESIZE       = 2,   //sin payload — trigger de recompute
    WINDOW_ACK_RESIZE   = 3,   //int seq
    WINDOW_SET_OPACITY  = 4,   //int (0-255)
    WINDOW_SET_CAPTION  = 5,   //text (bytes contiguos, no null-terminated)
    WINDOW_SET_ICON     = 6,   //text (path)
    WINDOW_SWAP_BUFFER  = 7,   //sin payload — cliente confirma que escribio al back slot; server flip front
};

//Header contiguo al inicio del payload de csCommandObject.
struct WindowCommandHeader {
    int opcode;   //eWindowOpcode (o eClipboardOpcode / eDebugOpcode / eDebugBufferOpcode segun handle)
    //seguido de 0..N bytes opcode-specific.
};

//===== F4: Clipboard opcodes ================================================
//Enviados via csCommandObject(clipboardHandle, opcode, payload).
//Los eventos server→cliente migraron a EVENT_CLIPBOARD_DATA / EVENT_CLIPBOARD_LOST
//(via EventObject) — ver enum eEventKind en mkfreewire.h.
enum eClipboardOpcode {
    CLIPBOARD_CLAIM    = 1,   //payload: int wid, int shmkey, int len (SHM ring del owner)
    CLIPBOARD_REQUEST  = 2,   //payload: int wid_requester
};

//===== F5: Debug bus subscription opcodes ===================================
//Enviados via csCommandObject(debugSubHandle, opcode, payload).
//Los eventos migraron a EVENT_DEBUG_BUFFER_ADD/REMOVE/TICK (via EventObject)
//y los bytes del evento viajan por SHM ring (DebugBufferObject).
enum eDebugOpcode {
    DEBUG_SUBSCRIBE   = 1,   //payload: DebugSubscribeMask (channelMask + minSeverity)
    DEBUG_UNSUBSCRIBE = 2,   //sin payload
};

//===== Debug SHM ring opcode ================================================
//csCommandObject(debugBufHandle, DEBUG_NOTIFY, no-payload):
//  Producer aviso que hay nuevos slots. Server broadcast EVENT_DEBUG_TICK
//  a todos subscribers. Fire-and-forget.
enum eDebugBufferOpcode {
    DEBUG_NOTIFY = 1,
};

#endif
