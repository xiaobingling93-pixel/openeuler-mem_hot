#include <pmu.h>
#include <symbol.h>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <queue>

using namespace std;

constexpr unsigned long KERNEL_BASE_ADDR = 0xffff000000000000UL;
constexpr int SAMPLE_PERIOD = 2048;
constexpr int TOP_K = 10;

void InitSPEAttr(struct PmuAttr &attr)
{
    attr = {};
    attr.evtList = nullptr;
    attr.numEvt = 0;
    attr.pidList = nullptr;
    attr.numPid = 0;
    attr.cpuList = nullptr;
    attr.numCpu = 0;
    attr.evtAttr = nullptr;
    attr.period = SAMPLE_PERIOD;
    attr.useFreq = 0;
    attr.excludeUser = 0;
    attr.excludeKernel = 0;
    attr.symbolMode = RESOLVE_ELF;
    attr.callStack = 0;
    attr.dataFilter = SPE_DATA_ALL;
    attr.evFilter = SPE_EVENT_RETIRED;
    attr.minLatency = 0x60;
    attr.includeNewFork = 0;
}

bool IsKernelAddr(unsigned long addr)
{
    return addr >= KERNEL_BASE_ADDR;
}

int OpenSPE()
{
    struct PmuAttr attr;
    InitSPEAttr(attr);
    int pd = PmuOpen(SPE_SAMPLING, &attr);
    if (pd == -1) {
        return -1;
    }
    return pd;
}

int main()
{
    auto fd = openSPE();
    PmuEnable(fd);

    sleep(1);

    PmuDisable(fd);

    PmuData *data;
    auto len = PmuRead(fd, &data);

    map<std::string, int> symbol_name_count;
    map<unsigned long, int> virtual_addr_count;

    for (int i = 0; i < len; i++) {
        Stack *stack = data[i].stack;
        while (stack) {
            if (strcmp(stack->symbol->module, "[kernel]") == 0) {
                printf("module %s, symbole %s\n", stack->symbol->module, stack->symbol->symbolName);
                symbol_name_count[stack->symbol->symbolName]++;
            }
            stack = stack->next;
        }
    }

    priority_queue<pair<int, std::string>> pq; // 大顶堆
    for (auto &item : symbol_name_count) {
        pq.push(make_pair(item.second, item.first.data()));
    }

    int topK = TOP_K;
    while (topK-- && !pq.empty()) {
        auto item = pq.top();
        pq.pop();
        printf("%s: %d\n", item.second.data(), item.first);
    }
}