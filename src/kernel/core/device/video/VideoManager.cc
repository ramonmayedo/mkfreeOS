/*Copyright (C) 2019  Ramón Mayedo Morales (mkfreeos@gmail.com)

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>
*/

#include "VideoManager.h"

VideoManager::VideoManager() : primaryId(-1) {}

void VideoManager::initialize() {
    devices.initialize();
    vdevs.initialize();
    idevs.initialize();
    primaryId = -1;
}

bool VideoManager::onDevice(IDevice* device, IDeviceManagerPublic* dm) {
    (void) dm;
    IVideoDevice* v = (IVideoDevice*) device->queryInterface(IID_VIDEO);
    if (!v) return false;

    int id = vdevs.count();
    vdevs.add(v);
    idevs.add(device);       //idev paralelo — necesario para DeviceManager::createHandle
    devices.add(new VideoDeviceInfo{ id, v });

    //Primary: primer device gana; si mas tarde llega un GRAPHIC y el actual
    //no lo es, promocionar. Preserva la semantica del pase diferido anterior
    //(BxVGA gana a VGA text) sin necesitar un scan tras la enumeracion.
    VideoEntry* e = v->getEntry();
    if (primaryId == -1) {
        primaryId = id;
    } else if (e && e->kind == VIDEO_GRAPHIC) {
        IVideoDevice* cur = vdevs.getItem(primaryId);
        VideoEntry*   ce  = cur ? cur->getEntry() : 0;
        if (!ce || ce->kind != VIDEO_GRAPHIC) primaryId = id;
    }
    return true;
}

bool VideoManager::setMode(int id, const VideoMode &mode) {
    VideoDeviceInfo* info = getInfo(id);
    if (!info) return false;
    return info->device->setMode(mode);
}

void VideoManager::listModes(int id, List<VideoMode*> &out) {
    VideoDeviceInfo* info = getInfo(id);
    if (!info) return;
    info->device->listModes(out);
}

VideoDeviceInfo* VideoManager::getInfo(int id) {
    if (id < 0 || id >= devices.count()) return 0;
    return devices.getItem(id);
}

VideoEntry* VideoManager::getEntry(int id) {
    VideoDeviceInfo* info = getInfo(id);
    if (!info) return 0;
    return info->device->getEntry();
}

IVideoDevice* VideoManager::getPrimary() {
    if (primaryId < 0 || primaryId >= vdevs.count()) return 0;
    return vdevs.getItem(primaryId);
}

IDevice* VideoManager::getPrimaryAsDevice() {
    if (primaryId < 0 || primaryId >= idevs.count()) return 0;
    return idevs.getItem(primaryId);
}

int  VideoManager::getPrimaryId()          { return primaryId; }
void VideoManager::setPrimaryId(int id)    { primaryId = id; }
int  VideoManager::getCountDevice()        { return devices.count(); }
