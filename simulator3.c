#include "coursework.c"
#include "linkedlist.c"
#include <threads.h>

LinkedList readyQueue = LINKED_LIST_INITIALIZER;
LinkedList termQueue = LINKED_LIST_INITIALIZER;
int cPID;
int currentNumProcesses=0;
int rQsize =0;
int tQsize =0;
int countRemoved =0;
double avgResp=0;
double avgTAT=0;
int totalNumProc = 0;
int createProc(){
    while((currentNumProcesses<MAX_CONCURRENT_PROCESSES)&&(totalNumProc<NUMBER_OF_PROCESSES)){
        Process *cProcess=generateProcess(cPID++);
        printf("GENERATOR - CREATED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        addLast(cProcess,&readyQueue);
        rQsize++;
        printf("QUEUE - ADDED: [QUEUE = READY, Size = %d, PID = %d, Priority = %d]\n", rQsize, cProcess->iPID, cProcess->iPriority);
        printf("GENERATOR - ADMITTED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        currentNumProcesses++;
        totalNumProc++;
        if(totalNumProc==NUMBER_OF_PROCESSES){
            printf("GENERATOR: Finished\n");
        }
    }
    thrd_yield();
}
int simProc(){
    while(currentNumProcesses==5||rQsize!=0&&tQsize==0){
        int rBT=0;
        Process* cProcess=getHead(readyQueue)->pData;
        removeFirst(&readyQueue);
        rQsize--;
        printf("QUEUE - REMOVED: [QUEUE = READY, Size = %d, PID = %d, Priority = %d]\n",rQsize, cProcess->iPID, cProcess->iPriority);
        runPreemptiveProcess(cProcess,false);
        printf("SIMULATOR - CPU 0: RR [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        rBT=cProcess->iRemainingBurstTime;
        switch(rBT){
            case 0:
                currentNumProcesses--;
                printf("SIMULATOR - CPU 0 - TERMINATED: [PID = %d, ResponseTime = %d, TurnAroundTime = %ld]\n",cProcess->iPID,5*(cProcess->iPID),getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning));
                addLast(cProcess,&termQueue);
                tQsize++;
                printf("QUEUE - ADDED: [QUEUE = TERMINATED, Size = %d, PID = %d, Priority = %d]\n", tQsize, cProcess->iPID, cProcess->iPriority);
                avgResp+=getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oFirstTimeRunning);
                avgTAT+=getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning);
                break;
            default:
                addLast(cProcess,&readyQueue);
                rQsize++;
                printf("QUEUE - ADDED: [QUEUE = READY, Size = %d, PID = %d, Priority = %d]\n", rQsize, cProcess->iPID, cProcess->iPriority);
                printf("SIMULATOR - CPU 0 - READY: [PID = %d, Priority = %d]\n",cProcess->iPID,cProcess->iPriority);
                break;
        }
    }
    thrd_yield();
}
int delProc(){
    while(tQsize!=0){
        Process*cProcess = getHead(termQueue)->pData;
        removeFirst(&termQueue);
        tQsize--;
        countRemoved++;
        printf("QUEUE - REMOVED: [Queue = TERMINATED, Size = %d, PID = %d, Priority = %d]\n",tQsize,cProcess->iPID,cProcess->iPriority);
        printf("TERMINATION DAEMON - CLEARED: [#iTerminated = %d, PID = %d, Priority = %d]\n",countRemoved,cProcess->iPID,cProcess->iPriority);
        destroyProcess(cProcess);
    }
    thrd_yield();
}
int main(int argc, char** argv){
    thrd_t genProcess;
    thrd_t delProcess;
    thrd_t simProcess;
    cPID=0;
    while(totalNumProc<NUMBER_OF_PROCESSES || (rQsize!=0 || tQsize!=0)){
        thrd_create(&genProcess,createProc,NULL);
        thrd_join(genProcess,NULL);
        thrd_create(&simProcess,simProc,NULL);
        thrd_join(simProcess,NULL);
        thrd_create(&delProcess,delProc,NULL);
        thrd_join(delProcess,NULL);
    }
    printf("TERMINATION DAEMON: Finished\n");
    printf("TERMINATION DAEMON: [Average Response Time = %f, Average Turn Around Time = %f]\n",(avgResp/NUMBER_OF_PROCESSES),(avgTAT/NUMBER_OF_PROCESSES));
    printf("SIMULATOR: Finished\n");
    thrd_exit(thrd_success);
}