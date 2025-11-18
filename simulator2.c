#include "coursework.c"
#include "linkedlist.c"

int main(int argc, char** argv){
    LinkedList readyQueue = LINKED_LIST_INITIALIZER;
    LinkedList termQueue = LINKED_LIST_INITIALIZER;
    Process *cProcess;
    double avgResp=0, avgTAT=0;
    int numProc = NUMBER_OF_PROCESSES;
    int cGenProc =0;
    int rBT =0;
    /*Generate processes*/
    while(cGenProc<numProc){
        cProcess= generateProcess(cGenProc);
        printf("GENERATOR - CREATED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        addLast(cProcess,&readyQueue);
        printf("QUEUE - ADDED: [QUEUE = READY, Size = %d, PID = %d, Priority = %d]\n", cGenProc, cProcess->iPID, cProcess->iPriority);
        printf("GENERATOR - ADMITTED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        cGenProc++;
    }
    printf("GENERATOR: Finished\n");
    /*Run processes*/
    while(cGenProc>0){
        cProcess=getHead(readyQueue)->pData;
        removeFirst(&readyQueue);
        printf("QUEUE - REMOVED: [QUEUE = READY, Size = %d, PID = %d, Priority = %d]\n", cGenProc-1, cProcess->iPID, cProcess->iPriority);
        runPreemptiveProcess(cProcess,false);
        printf("SIMULATOR - CPU 0: RR [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        rBT=cProcess->iRemainingBurstTime;
        switch(rBT){
            case 0:
                cGenProc--;
                printf("SIMULATOR - CPU 0 - TERMINATED: [PID = %d, ResponseTime = %d, TurnAroundTime = %ld]\n",cProcess->iPID,5*(cProcess->iPID),getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning));
                addLast(cProcess,&termQueue);
                printf("QUEUE - ADDED: [QUEUE = TERMINATED, Size = %d, PID = %d, Priority = %d]\n", NUMBER_OF_PROCESSES-cGenProc, cProcess->iPID, cProcess->iPriority);
                avgResp+=5*(cProcess->iPID);
                avgTAT+=getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning);
                break;
            default:
                addLast(cProcess,&readyQueue);
                printf("QUEUE - ADDED: [QUEUE = READY, Size = %d, PID = %d, Priority = %d]\n", cGenProc, cProcess->iPID, cProcess->iPriority);
                printf("SIMULATOR - CPU 0 - READY: [PID = %d, Priority = %d]\n",cProcess->iPID,cProcess->iPriority);
                break;
        }
    }
    printf("SIMULATOR: Finished\n");
    /*Terminate processes*/
    while(cGenProc<10){
        cGenProc++;
        cProcess=getHead(termQueue)->pData;
        removeFirst(&termQueue);
        printf("QUEUE - REMOVED: [Queue = TERMINATED, Size = %d, PID = %d, Priority = %d]\n",NUMBER_OF_PROCESSES-cGenProc,cProcess->iPID,cProcess->iPriority);
        printf("TERMINATION DAEMON - CLEARED: [#iTerminated = %d, PID = %d, Priority = %d]\n",cGenProc,cProcess->iPID,cProcess->iPriority);
        destroyProcess(cProcess);
    }
    printf("TERMINATION DAEMON: Finished\n");
    printf("TERMINATION DAEMON: [Average Response Time = %f, Average Turn Around Time = %f]\n",(avgResp/NUMBER_OF_PROCESSES),(avgTAT/NUMBER_OF_PROCESSES));
    return 0;
}