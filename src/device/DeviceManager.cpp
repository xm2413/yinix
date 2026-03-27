#include "DeviceManager.h"
#include <iostream>
#include <iomanip>
#include <queue>

// 初始化固定设备池（课程演示用）。
DeviceManager::DeviceManager(ProcessManager& pm) : procMgr(pm) {
    devices.emplace_back("printer0", "printer");
    devices.emplace_back("disk0",    "disk");
    devices.emplace_back("disk1",    "disk");
    devices.emplace_back("keyboard0","keyboard");
    devices.emplace_back("screen0",  "screen");
}

Device* DeviceManager::find(const std::string& name) {
    for (auto& d : devices)
        if (d.name == name) return &d;
    return nullptr;
}

bool DeviceManager::allocate(const std::string& name, int pid) {
    Device* d = find(name);
    if (!d) { std::cout << "错误: 设备 '" << name << "' 不存在\n"; return false; }
    if (!procMgr.isActive(pid)) {
        std::cout << "错误: 进程 [" << pid << "] 不存在或已终止\n";
        return false;
    }
    if (d->status == DeviceStatus::BUSY && d->ownerPid == pid) {
        std::cout << "设备 '" << name << "' 已被进程 [" << pid << "] 占用\n";
        return false;
    }
    if (d->status == DeviceStatus::BUSY) {
        d->waitQueue.push(pid);
        std::cout << "设备 '" << name << "' 正忙，进程 [" << pid
                  << "] 已进入等待队列\n";
        procMgr.blockProcess(pid);
        return true;
    }
    d->status = DeviceStatus::BUSY;
    d->ownerPid = pid;
    std::cout << "设备 '" << name << "' 已分配给进程 [" << pid << "]\n";
    return true;
}

bool DeviceManager::release(const std::string& name) {
    Device* d = find(name);
    if (!d) { std::cout << "错误: 设备 '" << name << "' 不存在\n"; return false; }
    if (d->status == DeviceStatus::IDLE) { std::cout << "设备 '" << name << "' 本就空闲\n"; return false; }
    d->status = DeviceStatus::IDLE;
    d->ownerPid = -1;
    std::cout << "设备 '" << name << "' 已释放\n";
    assignNextWaiting(*d);
    return true;
}

void DeviceManager::listDevices() {
    std::cout << std::left
              << std::setw(14) << "设备名"
              << std::setw(12) << "类型"
              << std::setw(8)  << "状态"
              << std::setw(10) << "占用PID"
              << "等待数\n"
              << std::string(52, '-') << "\n";
    for (auto& d : devices) {
        std::cout << std::setw(14) << d.name
                  << std::setw(12) << d.type
                  << std::setw(8)  << (d.status == DeviceStatus::IDLE ? "空闲" : "占用")
                  << std::setw(10) << (d.status == DeviceStatus::IDLE ? "-" : std::to_string(d.ownerPid))
                  << d.waitQueue.size() << "\n";
    }
}

void DeviceManager::releaseByPid(int pid) {
    // 进程退出后，回收其占用的全部设备，并从等待队列中移除。
    for (auto& d : devices) {
        removeWaitingPid(d, pid);
        if (d.ownerPid == pid) {
            d.status = DeviceStatus::IDLE;
            d.ownerPid = -1;
            std::cout << "设备 '" << d.name << "' 随进程 [" << pid << "] 退出自动释放\n";
            assignNextWaiting(d);
        }
    }
}

void DeviceManager::assignNextWaiting(Device& device) {
    while (!device.waitQueue.empty()) {
        int nextPid = device.waitQueue.front();
        device.waitQueue.pop();
        if (!procMgr.isBlocked(nextPid)) continue;

        procMgr.wakeProcess(nextPid);
        device.status = DeviceStatus::BUSY;
        device.ownerPid = nextPid;
        std::cout << "设备 '" << device.name << "' 已自动分配给等待进程 ["
                  << nextPid << "]\n";
        return;
    }
}

void DeviceManager::removeWaitingPid(Device& device, int pid) {
    std::queue<int> filtered;
    while (!device.waitQueue.empty()) {
        int queuedPid = device.waitQueue.front();
        device.waitQueue.pop();
        if (queuedPid != pid) filtered.push(queuedPid);
    }
    device.waitQueue.swap(filtered);
}
