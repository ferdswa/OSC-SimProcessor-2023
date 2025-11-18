#include "coursework.c"
#include "linkedlist.c"
#include <pthread.h>
void*createProc();
void*simProc();
void*delProc();
void*ioDaemon();
void*boosterDaemon();
LinkedList readyQueues[NUMBER_OF_CPUS][NUMBER_OF_PRIORITY_LEVELS/NUMBER_OF_CPUS];
LinkedList ioQueues[NUMBER_OF_IO_DEVICES];
LinkedList termQueue = LINKED_LIST_INITIALIZER;
Process* processTable[SIZE_OF_PROCESS_TABLE];
bool occupied[NUMBER_OF_PRIORITY_LEVELS];
int occupiedCount[NUMBER_OF_PRIORITY_LEVELS];
int ioQueueCount[NUMBER_OF_IO_DEVICES];
int prioLevels = NUMBER_OF_PRIORITY_LEVELS,cPID=0,currentNumProcesses=0,rQsize =0,tQsize =0,prioQtoDel=0,countRemoved =0,lowestPrio=-1,totalNumProc = 0;
int divd, mod, cpucount=NUMBER_OF_CPUS+1; 
double avgResp=0;
double avgTAT=0;
bool firstBoost=true,canGen=true,canSim=false;
bool ioInQueue=false;
void* createProc(){
    while((currentNumProcesses<MAX_CONCURRENT_PROCESSES)&&(totalNumProc<NUMBER_OF_PROCESSES)){
        Process *cProcess=generateProcess(cPID++);
        divd = cProcess->iPriority/cpucount;
        mod = cProcess->iPriority%cpucount;
        addLast(cProcess,&readyQueues[mod][divd]);
        occupied[cProcess->iPriority] = true;
        occupiedCount[cProcess->iPriority]++;
        rQsize++;
        currentNumProcesses++;
        totalNumProc++;
        processTable[cProcess->iPID]=cProcess;
        printf("GENERATOR - CREATED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        printf("GENERATOR - ADDED TO TABLE: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", processTable[cProcess->iPID]->iPID, processTable[cProcess->iPID]->iPriority, processTable[cProcess->iPID]->iBurstTime, processTable[cProcess->iPID]->iRemainingBurstTime);
        printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",cProcess->iPriority, occupiedCount[cProcess->iPriority], cProcess->iPID, cProcess->iPriority);
        printf("GENERATOR - ADMITTED: [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n", cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
        if(totalNumProc==NUMBER_OF_PROCESSES){
            printf("GENERATOR: Finished\n");
        }
    }
    canGen=false;
    canSim=true;
    pthread_exit(NULL);
}
void* simProc(void*nCPU){
    int thisCPU = *((int*)nCPU);
   
    Process* cProcess;
    while(currentNumProcesses==MAX_CONCURRENT_PROCESSES||rQsize!=0&&tQsize==0){
        int startIndex = thisCPU*(NUMBER_OF_PROCESSES/cpucount);
        int rBT=0, i=startIndex;
        bool foundLowest=false;
        while(!foundLowest && i<(startIndex+(NUMBER_OF_PROCESSES/cpucount))){
            if(occupied[i]==true)
            {
                foundLowest=true;
                lowestPrio=i;
            }
            else{
                i++;
            }
        }
        if(foundLowest){
            cProcess=getHead(readyQueues[thisCPU][lowestPrio-thisCPU*(NUMBER_OF_PROCESSES/cpucount)])->pData;
            removeFirst(&readyQueues[thisCPU][lowestPrio-thisCPU*(NUMBER_OF_PROCESSES/cpucount)]);
            rQsize--;
            printf("QUEUE - REMOVED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",i,occupiedCount[i], cProcess->iPID, cProcess->iPriority);
            if(cProcess->iPriority<prioLevels/2){
                /*More urgent processes - FCFS*/
                runNonPreemptiveProcess(cProcess,true);
                printf("SIMULATOR - CPU %d: FCFS [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n",thisCPU, cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
            }
            else{
                /*Less urgent processes - RR*/
                runPreemptiveProcess(cProcess,true);
                printf("SIMULATOR - CPU %d: RR [PID = %d, Priority = %d, InitialBurstTime = %d, RemainingBurstTime = %d]\n",thisCPU, cProcess->iPID, cProcess->iPriority, cProcess->iBurstTime, cProcess->iRemainingBurstTime);
            }
            rBT=cProcess->iRemainingBurstTime;
            switch(rBT){
                case 0:
                    currentNumProcesses--;
                    printf("SIMULATOR - CPU %d - TERMINATED: [PID = %d, ResponseTime = %d, TurnAroundTime = %d]\n",thisCPU,cProcess->iPID,getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oFirstTimeRunning),getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning));
                    addLast(cProcess,&termQueue);
                    tQsize++;
                    printf("QUEUE - ADDED: [Queue = TERMINATED, Size = %d, PID = %d, Priority = %d]\n", tQsize, cProcess->iPID, cProcess->iPriority);
                    avgResp+=getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oFirstTimeRunning);
                    avgTAT+=getDifferenceInMilliSeconds(cProcess->oTimeCreated,cProcess->oLastTimeRunning);
                    prioQtoDel = i;
                    break;
                default:
                    if(cProcess->iState==BLOCKED){
                        printf("SIMULATOR - CPU %d - I/O BLOCKED: [PID = %d, Priority = %d, Device = %d\n",thisCPU, cProcess->iPID, cProcess->iPriority, cProcess->iDeviceID);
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
                        addLast(cProcess,&readyQueues[thisCPU][lowestPrio-thisCPU*(NUMBER_OF_PROCESSES/cpucount)]);
                        rQsize++;
                        printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",i,occupiedCount[i], cProcess->iPID, cProcess->iPriority);
                        printf("SIMULATOR - CPU %d - READY: [PID = %d, Priority = %d]\n",thisCPU,cProcess->iPID,cProcess->iPriority);
                    }
                    break;
            }
            canSim=false;
        }
        else{
            break;
        }
    }
    pthread_exit(NULL);
}
void* delProc(){
    Process* cProcess;
    while(tQsize!=0){
        cProcess = getHead(termQueue)->pData;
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
    canGen=true;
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
            addLast(cProcess,&readyQueues[cProcess->iPriority/cpucount][cProcess->iPriority%cpucount]);
            occupied[cProcess->iPriority]=true;
            occupiedCount[cProcess->iPriority]++;
            rQsize++;//restore ready q size which was lowered when process was blocked
            printf("QUEUE - ADDED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n", cProcess->iPriority, occupiedCount[cProcess->iPriority], cProcess->iPID, cProcess->iPriority);
        }
    }
    ioInQueue=false;
    canSim=true;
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
            cProcess=getHead(readyQueues[i%cpucount][i/cpucount])->pData;
            removeFirst(&readyQueues[i%cpucount][i/cpucount]);
            addLast(cProcess,&readyQueues[0][(prioLevels/cpucount)]);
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
            printf("SIm segf %d, %d\n", prioLevels%cpucount, (prioLevels/cpucount));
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
    int thisCPU=0;
    gettimeofday(&lastBoost,NULL);
    gettimeofday(&lastIO,NULL);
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
        if(canGen){
            pthread_create(&genProcess,NULL,createProc,NULL);
            pthread_join(genProcess,NULL);
        }
        if(canSim&&!canGen){
            pthread_create(&simProcess,NULL,simProc,&thisCPU);
            pthread_join(simProcess,NULL);
            thisCPU++;
            if(thisCPU>NUMBER_OF_CPUS)
                thisCPU=0;
        }
        if(tQsize!=0){
            pthread_create(&delProcess,NULL,delProc,NULL);
            pthread_join(delProcess,NULL);
        }
    }
    printf("TERMINATION DAEMON: Finished\n");
    printf("TERMINATION DAEMON: [Average Response Time = %f, Average Turn Around Time = %f]\n",(avgResp/NUMBER_OF_PROCESSES),(avgTAT/NUMBER_OF_PROCESSES));
    printf("SIMULATOR: Finished\n");
    printf("I/O DAEMON: Finished\n");
    printf("BOOSTER DAEMON: Finished\n");
    return 0;
}