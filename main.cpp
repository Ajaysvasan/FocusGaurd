#include<windows.h>
#include<iostream>
#include<psapi.h>
#include<unordered_map>
#include<set>
#include<vector>
#include<mutex>
#include<chrono>
#include<thread>
#include<atomic>
#include<ctime>
#include<fstream>

std::atomic<bool> sessionActive(true);

std::ostream& operator<<(std::ostream& COUT , std::unordered_map<std::string , DWORD>&processNameId){
    for(const auto& it:processNameId){
        COUT<<it.first<<": "<<it.second<<"\n";
    }
    return COUT;
}

void logs(std::string processName , DWORD PID , auto time){
    std::string Path = "blockedProcessLogs.log";
    std::fstream file;
    file.open(Path , std::ios::app);
    if(file.is_open()){
        file<<"The process "<<processName<<" with process ID "<<PID<<" has been terminated at "<<time<<"\n";
    }
    file.close();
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
        std::cout<<"The process("<<PID<<") was closed successfully"<<"\n";
        CloseHandle(hProcess);
    }else{
        DWORD err = GetLastError();
        std::cerr<<"Failded to open the process with PID "<<PID<<"\n";
        std::cerr<<"OpenProcess failed. Error "<<err<<"\n";
    }
}

void sessionTime(int hours){
    for(int i = hours*3600;i>=0;--i){
        std::cout<<"Time left: "<<i<<" Seconds\n";
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    sessionActive.store(false);
}

void processMonitor(std::vector<std::string>& restrictedProcess){
    while(sessionActive.load()){

        std::unordered_map<std::string , DWORD> processNameID = getProcessNameID();

        for(const auto& process:restrictedProcess){
            if(processNameID.find(process)!= processNameID.end()){
                DWORD PID = processNameID[process];
                killProcess(PID);
                time_t now =time(NULL);
                logs(process , PID , now);
            }
        }
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    }
}

int main(){ 
    std::string input;
    std::vector<std::string> restrictedProcesses;
    std::cout<<"Enter the process that you want to block: (press q to exit)\n";
    while(true){
        std::getline(std::cin , input);
        if(input == "q"){
            break;
        }
        restrictedProcesses.push_back(input+".exe");
    }
    int sessionTiming;
    std::cout<<"\nEnter the session time\n";
    std::cin>>sessionTiming;

    std::thread monitorProcess(processMonitor , std::ref(restrictedProcesses));
    std::thread monitorSession(sessionTime , std::ref(sessionTiming) );
    
    monitorProcess.join();
    monitorSession.join();
    return 0;
}