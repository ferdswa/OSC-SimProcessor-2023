#include "coursework.c"
#include "linkedlist.c"
#include <pthread.h>
LinkedList readyQueues[NUMBER_OF_PRIORITY_LEVELS];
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
bool urgent = false;
bool occupied[NUMBER_OF_PRIORITY_LEVELS];
int occupiedCount[NUMBER_OF_PRIORITY_LEVELS];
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
            urgent=true;
            runNonPreemptiveProcess(cProcess,false);
            printf("SIMULATOR - CPU 0: FCFS [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        }
        else{
            /*Less urgent processes - RR*/
            urgent = false;
            runPreemptiveProcess(cProcess,false);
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
                addLast(cProcess,&readyQueues[i]);
                rQsize++;
                printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",i,occupiedCount[i], cProcess->iPID, cProcess->iPriority);
                printf("SIMULATOR - CPU 0 - READY: [PID = %d, Priority = %d]\n",cProcess->iPID,cProcess->iPriority);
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
    struct timeval boostTime, cTime;
    int i;
    gettimeofday(&boostTime,NULL);
    cPID=0;
    for(i=0;i<prioLevels;i++){
        occupied[i]=false;
        occupiedCount[i]=0;
    }
    firstBoost=true;
    while(totalNumProc<NUMBER_OF_PROCESSES || rQsize!=0 || tQsize!=0){
        gettimeofday(&cTime,NULL);
        if(getDifferenceInMilliSeconds(boostTime,cTime)>=BOOST_INTERVAL){
            pthread_create(&booster,NULL,boosterDaemon,NULL);
            pthread_join(booster,NULL);
            gettimeofday(&boostTime,NULL);
        }
        pthread_create(&genProcess,NULL,createProc,NULL);
        pthread_join(genProcess,NULL);
        pthread_create(&simProcess,NULL,simProc,NULL);
        pthread_join(simProcess,NULL);
        pthread_create(&delProcess,NULL,delProc,NULL);
        pthread_join(delProcess,NULL);
    }
    printf("TERMINATION DAEMON: Finished\n");
    printf("TERMINATION DAEMON: [Average Response Time = %f, Average Turn Around Time = %f]\n",(avgResp/NUMBER_OF_PROCESSES),(avgTAT/NUMBER_OF_PROCESSES));
    printf("SIMULATOR: Finished\n");
    printf("BOOSTER DAEMON: Finished\n");
    return 0;
}