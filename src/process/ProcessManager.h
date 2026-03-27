#pragma once
#include "PCB.h"
#include <deque>
#include <map>

// 进程管理器：维护进程表、就绪队列，并提供 RR 调度。
enum class SchedulePolicy {
    RR,
    PRIORITY
};

class ProcessManager {
public:
    ProcessManager();

    // 创建进程并进入就绪队列，返回 PID。
    int  createProcess(const std::string& name, int priority = 0);

    // 终止/阻塞/唤醒指定 PID，成功返回 true。
    bool killProcess(int pid);
    bool blockProcess(int pid);
    bool wakeProcess(int pid);

    // 切换/查询调度策略。
    bool setSchedulePolicy(const std::string& policyName);
    std::string getSchedulePolicy() const;

    // 对外暴露基础状态查询，供其他模块联动使用。
    bool isActive(int pid) const;
    bool isBlocked(int pid) const;

    // 触发一次时间片轮转调度。
    void tick();           // 时间片轮转调度一次

    // 打印当前非终止进程表。
    void listProcesses(); // 打印进程表

private:
    // PID -> PCB。
    std::map<int, PCB> table;

    // 就绪队列（FIFO）。
    std::deque<int> readyQueue;

    // PID 分配器、调度策略与当前运行进程。
    int nextPid = 1;
    SchedulePolicy policy = SchedulePolicy::RR;
    int runningPid = -1;  // 当前运行的 PID，-1 表示无

    // 状态枚举转文本。
    std::string stateStr(ProcessState s);
    int selectNextReadyPid();
};
