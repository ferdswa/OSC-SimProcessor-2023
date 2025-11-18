#include "coursework.c"
#include "linkedlist.c"
#include <threads.h>

LinkedList readyQueues[] = {LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER,LINKED_LIST_INITIALIZER};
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
bool urgent = false;
bool occupied[NUMBER_OF_PRIORITY_LEVELS];
int occupiedCount[NUMBER_OF_PRIORITY_LEVELS];
int createProc(){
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
    thrd_exit(thrd_success);
}
int simProc(){
    while(currentNumProcesses==5||rQsize!=0&&tQsize==0){
        int rBT=0, i=0;
        bool foundLowest=false;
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
        Process* cProcess=getHead(readyQueues[lowestPrio])->pData;
        removeFirst(&readyQueues[lowestPrio]);
        rQsize--;
        printf("QUEUE - REMOVED: [Queue = READY %d, Size = %d, PID = %d, Priority = %d]\n",cProcess->iPriority,occupiedCount[cProcess->iPriority]-1, cProcess->iPID, cProcess->iPriority);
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
                break;
            default:
                if(urgent){/*Adds to start of q for prioritised proc - first come first served*/
                    addFirst(cProcess,&readyQueues[cProcess->iPriority]);
                }
                else{/*Adds to end of q for other proc - round robin*/
                    addLast(cProcess,&readyQueues[cProcess->iPriority]);
                }
                rQsize++;
                printf("QUEUE - ADDED: [Queue = Ready %d, Size = %d, PID = %d, Priority = %d]\n", cProcess->iPriority,occupiedCount[cProcess->iPriority], cProcess->iPID, cProcess->iPriority);
                printf("SIMULATOR - CPU 0 - READY: [PID = %d, Priority = %d]\n",cProcess->iPID,cProcess->iPriority);
                break;
        }
    }
    thrd_exit(thrd_success);
}
int delProc(){
    while(tQsize!=0){
        Process*cProcess = getHead(termQueue)->pData;
        processTable[cProcess->iPID]=NULL;
        removeFirst(&termQueue);
        occupiedCount[cProcess->iPriority]--;
        if(occupiedCount[cProcess->iPriority]==0){
            occupied[cProcess->iPriority]=false;
        }
        tQsize--;
        countRemoved++;
        printf("QUEUE - REMOVED: [Queue = TERMINATED, Size = %d, PID = %d, Priority = %d]\n",tQsize,cProcess->iPID,cProcess->iPriority);
        printf("TERMINATION DAEMON - CLEARED: [#iTerminated = %d, PID = %d, Priority = %d]\n",countRemoved,cProcess->iPID,cProcess->iPriority);
        cPID=cProcess->iPID;
        destroyProcess(cProcess);
    }
    thrd_exit(thrd_success);
}
int main(int argc, char** argv){
    thrd_t genProcess;
    thrd_t delProcess;
    thrd_t simProcess;
    cPID=0;
    for(int i=0;i<16;i++){
        occupied[i]=false;
        occupiedCount[i]=0;
    }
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
    return 0;
}