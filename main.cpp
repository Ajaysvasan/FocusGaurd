#include<windows.h>
#include<iostream>
#include<psapi.h>
#include<unordered_map>

std::unordered_map<std::string , DWORD>getProcessNameID();

void killProcess(DWORD PID);

int main(){
    for(auto const& it:getProcessNameID()){
        if(it.first == "RiotClientCrashHandler.exe"){
            killProcess(it.second);
            return 0;
        }
    }
    return 0;
}

std::unordered_map<std::string , DWORD>getProcessNameID(){

    std::unordered_map<std::string , DWORD>ProcessNameId;

    // aProcess-> an array to hold the process ids 
    // cbNeeded  -> Stores number of bytes returned by EnumProcesses().
    // cProcesses -> Number of process IDs actually returned
    DWORD aProcess[1024] , cbNeeded , cProcesses;

    if(!EnumProcesses(aProcess , sizeof(aProcess) , &cbNeeded)){
        std::cerr<<"Invalid";
        return ProcessNameId;
    }

    cProcesses = cbNeeded / sizeof(DWORD);
    for(unsigned int i = 0;i<cProcesses;++i){ // Iterate thorught each PID
        if(aProcess[i] != 0){ // Skip the invalid ones (0)
            HANDLE hProcess = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION|PROCESS_VM_READ,FALSE , aProcess[i]);
            if(hProcess != NULL){
                HMODULE hMod;
                DWORD cbNeededModule;
                if(EnumProcessModules(hProcess , &hMod , sizeof(hMod) , &cbNeededModule)){
                    TCHAR szProcessName[MAX_PATH] = TEXT("<unknown>");
                    GetModuleBaseName(hProcess , hMod , szProcessName , sizeof(szProcessName));
                    ProcessNameId[std::string(szProcessName)] = aProcess[i];
                }
                CloseHandle(hProcess);
            }
        }
    }
    return ProcessNameId;
}

void killProcess(DWORD PID){
    HANDLE hProcess = OpenProcess(PROCESS_TERMINATE , FALSE , PID);
    if(hProcess != NULL){
        TerminateProcess(hProcess , 1);
        std::cout<<"The process was closed successfully"<<"\n";
        CloseHandle(hProcess);
    }else
        std::cerr<<"Failded to open the process with PID "<<PID<<"\n";
}