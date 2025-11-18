#include "coursework.c"
#include "linkedlist.c"
#include <pthread.h>
LinkedList readyQueues[NUMBER_OF_PRIORITY_LEVELS];
LinkedList ioQueues[NUMBER_OF_IO_DEVICES];
LinkedList termQueue = LINKED_LIST_INITIALIZER;
Process* processTable[SIZE_OF_PROCESS_TABLE];
int prioLevels = NUMBER_OF_PRIORITY_LEVELS;
int cPID;
int currentNumProcesses=0;
int rQsize =0;
int tQsize =0;
int countRemoved =0;
double avgResp=0;
double avgTAT=0;
int totalNumProc = 0;
int myPID=0;
int lowestPrio=-1;
int prioQtoDel=0;
bool firstBoost;
bool ioInQueue=false;
bool occupied[NUMBER_OF_PRIORITY_LEVELS];
int occupiedCount[NUMBER_OF_PRIORITY_LEVELS];
int ioQueueCount[NUMBER_OF_IO_DEVICES];
void* createProc(){
    while((currentNumProcesses<MAX_CONCURRENT_PROCESSES)&&(totalNumProc<NUMBER_OF_PROCESSES)){
        myPID=cPID;
        Process *cProcess=generateProcess(cPID++);
        addLast(cProcess,&readyQueues[cProcess->iPriority]);
        occupied[cProcess->iPriority] = true;
        occupiedCount[cProcess->iPriority]++;
        rQsize++;
        currentNumProcesses++;
        totalNumProc++;
        processTable[myPID]=cProcess;
        printf("GENERATOR - CREATED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        printf("GENERATOR - ADDED TO TABLE: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", processTable[myPID]->iPID, processTable[myPID]->iPriority, processTable[myPID]->iBurstTime, processTable[myPID]->iRemainingBurstTime);
        printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",cProcess->iPriority, occupiedCount[cProcess->iPriority], cProcess->iPID, cProcess->iPriority);
        printf("GENERATOR - ADMITTED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        if(totalNumProc==NUMBER_OF_PROCESSES){
            printf("GENERATOR: Finished\n");
        }
    }
    pthread_exit(NULL);
}
void* simProc(){
    while(currentNumProcesses==5||rQsize!=0&&tQsize==0){
        int rBT=0, i=0;
        bool foundLowest=false;
        Process* cProcess;
        while(!foundLowest){
            if(occupied[i]==true)
            {
                foundLowest=true;
                lowestPrio=i;
            }
            else{
                i++;
            }
        }
        cProcess=getHead(readyQueues[lowestPrio])->pData;
        removeFirst(&readyQueues[lowestPrio]);
        rQsize--;
        printf("QUEUE - REMOVED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",i,occupiedCount[i], cProcess->iPID, cProcess->iPriority);
        if(cProcess->iPriority<prioLevels/2){
            /*More urgent processes - FCFS*/
            runNonPreemptiveProcess(cProcess,true);
            printf("SIMULATOR - CPU 0: FCFS [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        }
        else{
            /*Less urgent processes - RR*/
            runPreemptiveProcess(cProcess,true);
            printf("SIMULATOR - CPU 0: RR [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        }
        rBT=cProcess->iRemainingBurstTime;
        switch(rBT){
            case 0:
                currentNumProcesses--;
                printf("SIMULATOR - CPU 0 - TERMINATED: [PID = %d, ResponseTime = %d, TurnAroundTime = %ld]\n",cProcess->iPID,getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oFirstTimeRunning),getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning));
                addLast(cProcess,&termQueue);
                tQsize++;
                printf("QUEUE - ADDED: [Queue = TERMINATED, Size = %d, PID = %d, Priority = %d]\n", tQsize, cProcess->iPID, cProcess->iPriority);
                avgResp+=getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oFirstTimeRunning);
                avgTAT+=getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning);
                prioQtoDel = i;
                break;
            default:
                if(cProcess->iState==BLOCKED){
                    printf("SIMULATOR - CPU 0 - I/O BLOCKED: [PID = %d, Priority = %d, Device = %d\n", cProcess->iPID, cProcess->iPriority, cProcess->iDeviceID);
                    addLast(cProcess,&ioQueues[cProcess->iDeviceID]);
                    ioQueueCount[cProcess->iDeviceID]++;
                    ioInQueue=true;
                    occupiedCount[i]--;
                    if(occupiedCount[i]<=0){
                        occupied[i]=false;
                    }
                    printf("QUEUE - ADDED: [Queue = I/O %d, Size = %d, PID = %d, Priority = %d]\n", cProcess->iDeviceID, ioQueueCount[cProcess->iDeviceID], cProcess->iPID, cProcess->iPriority);
                }
                else{
                    addLast(cProcess,&readyQueues[i]);
                    rQsize++;
                    printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",i,occupiedCount[i], cProcess->iPID, cProcess->iPriority);
                    printf("SIMULATOR - CPU 0 - READY: [PID = %d, Priority = %d]\n",cProcess->iPID,cProcess->iPriority);
                }
                break;
        }
    }
    pthread_exit(NULL);
}
void* delProc(){
    while(tQsize!=0){
        Process*cProcess = getHead(termQueue)->pData;
        removeFirst(&termQueue);
        occupiedCount[prioQtoDel]--;
        if(occupiedCount[prioQtoDel]<=0){
            occupied[prioQtoDel]=false;
        }
        tQsize--;
        countRemoved++;
        printf("QUEUE - REMOVED: [Queue = TERMINATED, Size = %d, PID = %d, Priority = %d]\n",tQsize,cProcess->iPID,cProcess->iPriority);
        printf("TERMINATION DAEMON - CLEARED: [#iTerminated = %d, PID = %d, Priority = %d]\n",countRemoved,cProcess->iPID,cProcess->iPriority);
        cPID=cProcess->iPID;
        destroyProcess(cProcess);
    }
    pthread_exit(NULL);
}
void* ioDaemon(){
    Process* cProcess;
    for(int i = 0; i<NUMBER_OF_IO_DEVICES;i++){
        while(ioQueueCount[i]!=0){
            cProcess=getHead(ioQueues[i])->pData;
            removeFirst(&ioQueues[i]);
            ioQueueCount[i]--;
            printf("QUEUE - REMOVED: [Queue = I/O %d, Size = %d, PID = %d, Priority = %d]\n",cProcess->iDeviceID,ioQueueCount[i]-1,cProcess->iPID,cProcess->iPriority);
            unblockProcess(cProcess);
            printf("I/O DAEMON - UNBLOCKED: [PID = %d, Priority = %d]\n", cProcess->iPID, cProcess->iPriority);
            addLast(cProcess,&readyQueues[cProcess->iPriority]);
            occupied[cProcess->iPriority]=true;
            occupiedCount[cProcess->iPriority]++;
            rQsize++;//restore ready q size which was lowered when process was blocked
            printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n", cProcess->iPriority, occupiedCount[cProcess->iPriority], cProcess->iPID, cProcess->iPriority);
        }
    }
    ioInQueue=false;
    pthread_exit(NULL);
}
void* boosterDaemon(){
    Process* cProcess;
    if(firstBoost){
        printf("BOOSTER DAEMON: Created\n");
        firstBoost=false;
    }
    for(int i = (prioLevels/2)+1;i<prioLevels;i++){
        if(occupied[i]){
            cProcess=getHead(readyQueues[i])->pData;
            removeFirst(&readyQueues[i]);
            addLast(cProcess,&readyQueues[prioLevels/2]);
            occupiedCount[cProcess->iPriority]--;
            if(occupiedCount[cProcess->iPriority]==0){
                occupied[cProcess->iPriority]=false;
            }
            if(occupiedCount[prioLevels/2]<=0){
                occupied[prioLevels/2]=true;
            }
            occupiedCount[prioLevels/2]++;
            printf("QUEUE - REMOVED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",cProcess->iPriority,occupiedCount[i],cProcess->iPID,cProcess->iPriority);
            printf("BOOSTER DAEMON: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d] => Boosted to Level %d\n",cProcess->iPID,cProcess->iPriority,cProcess->iBurstTime,cProcess->iRemainingBurstTime, prioLevels/2);
            printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n", prioLevels/2, occupiedCount[prioLevels/2], cProcess->iPID, cProcess->iPriority);
        }
    }
    pthread_exit(NULL);
}
int main(int argc, char** argv){
    pthread_t genProcess;
    pthread_t delProcess;
    pthread_t simProcess;
    pthread_t booster;
    pthread_t IODaemon;
    struct timeval lastBoost, cTime, lastIO;
    int i;
    cPID=0;
    for(i=0;i<prioLevels;i++){
        occupied[i]=false;
        occupiedCount[i]=0;
        if(i<NUMBER_OF_IO_DEVICES)
            ioQueueCount[i]=0;
    }
    gettimeofday(&lastBoost,NULL);
    gettimeofday(&lastIO,NULL);
    firstBoost=true;
    while(totalNumProc<NUMBER_OF_PROCESSES || rQsize!=0 || tQsize!=0 || ioInQueue){
        gettimeofday(&cTime,NULL);
        if(getDifferenceInMilliSeconds(lastBoost,cTime)>=BOOST_INTERVAL){
            pthread_create(&booster,NULL,boosterDaemon,NULL);
            pthread_join(booster,NULL);
            gettimeofday(&lastBoost,NULL);
        }
        if(getDifferenceInMilliSeconds(lastIO, cTime)>=IO_DAEMON_INTERVAL){
            pthread_create(&IODaemon,NULL,ioDaemon,NULL);
            pthread_join(IODaemon,NULL);
            gettimeofday(&lastIO,NULL);
        }
        pthread_create(&genProcess,NULL,createProc,NULL);
        pthread_join(genProcess,NULL);
        pthread_create(&simProcess,NULL,simProc,NULL);
        pthread_join(simProcess,NULL);
        pthread_create(&delProcess,NULL,delProc,NULL);
        pthread_join(delProcess,NULL);
    }
    printf("TERMINATION DAEMON: Finished %d, %d\n", 15/4, 15%4);
    printf("TERMINATION DAEMON: [Average Response Time = %f, Average Turn Around Time = %f]\n",(avgResp/NUMBER_OF_PROCESSES),(avgTAT/NUMBER_OF_PROCESSES));
    printf("SIMULATOR: Finished\n");
    printf("I/O DAEMON: Finished\n");
    printf("BOOSTER DAEMON: Finished\n");
    return 0;
}