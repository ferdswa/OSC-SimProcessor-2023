#include "coursework.c"

int main(int argc, char** argv){
    Process *firstProcess;
    int rBT =0;
    firstProcess = generateProcess(0);
    rBT = firstProcess->iRemainingBurstTime;
    printf("GENERATOR - CREATED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", firstProcess->iPID, firstProcess->iPriority, firstProcess->iBurstTime, firstProcess->iRemainingBurstTime);
    while(rBT>0){
        runPreemptiveProcess(firstProcess, false);
        printf("SIMULATOR - CPU 0: RR [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", firstProcess->iPID, firstProcess->iPriority, firstProcess->iBurstTime, firstProcess->iRemainingBurstTime);
        rBT = firstProcess->iRemainingBurstTime;
    }
    printf("TERMINATOR - TERMINATED: [PID = %d, ResponseTime = %d, TurnAroundTime = %d]\n", firstProcess->iPID, firstProcess->iRemainingBurstTime, firstProcess->iBurstTime);
    destroyProcess(firstProcess);
    return 0;
}