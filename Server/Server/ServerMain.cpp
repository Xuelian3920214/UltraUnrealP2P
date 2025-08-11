#include <iostream>
#include <thread>
#include <WinSock2.h>

#include "Static.h"

#pragma comment(lib,"ws2_32.lib")
#pragma warning(disable:4996)

#define BUFFER_SIZE 1024
#define MAX_CLIENTS 1000

enum class IO_TYPE
{
	IO_READ,
	IO_WRITE
};

struct PER_IO_CONTEXT
{
	OVERLAPPED overlapped;
	WSABUF buffer;
	char data[BUFFER_SIZE];
	IO_TYPE ioType;
	SOCKET socket;
};

struct PER_HANDLE_CONTEXT
{
	SOCKET socket;
};

int ServerPort = 1339;
bool ShowConsole = true;
SOCKET ListenSocket;
HANDLE IOCPHandle;
bool IsRunning = true;

void InitArg(int argc, char* argv[]);
void SwitchParam(std::vector<std::string> Param);
void InitServer();
void ErrorExit(int Code, const std::string& Error);
void WorkThread();
void HandleMessage(const std::string& Message, SOCKET Socket);

void ErrorExit(int Code, const std::string& Error)
{
	std::cout << Error << std::endl;
	std::cout << "--------- Exit With Code " << Code << " ---------" << std::endl;
	Sleep(5000);
	exit(Code);
}

void InitArg(int argc, char* argv[])
{
	std::cout << "-------------- Ultra Unreal P2P --------------" << std::endl;
	std::cout << "Application Launch With Arg : " << argc << std::endl;

	for (int i = 0; i < argc; ++i) 
	{
		const std::string cur_arg = argv[i];
		std::cout << "Arg[" << i << "] : " << cur_arg << std::endl;
		std::vector<std::string> param = Static::BreakString(cur_arg, "#");
		SwitchParam(param);
	}

	std::cout << "----------------------------------------------\n" << std::endl;
}

void SwitchParam(std::vector<std::string> Param)
{
	if (Param.size() != 2)
	{
		return;
	}

	if (Param[0] == "port")
	{
		ServerPort = std::stoi(Param[1]);
	}
	else if (Param[0] == "console")
	{
		if (Param[1] == "true")
		{
			ShowConsole = true;
		}
		else
		{
			ShowConsole = false;
		}
		ShowWindow(GetConsoleWindow(), ShowConsole);
	}
}

void InitServer()
{
	WSADATA wsaData;
	WSAStartup(MAKEWORD(2, 2), &wsaData);

	ListenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (ListenSocket == INVALID_SOCKET)
	{
		ErrorExit(-1, "ListenSocket == INVALID_SOCKET");
	}
	std::cout << "[ListenSocket] Init Success" << std::endl;

	sockaddr_in serverAddr{};
	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons(ServerPort);
	serverAddr.sin_addr.s_addr = INADDR_ANY;

	if (bind(ListenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == -1)
	{
		ErrorExit(-1, "bind(ListenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == -1");
	}
	if (listen(ListenSocket, SOMAXCONN) == -1)
	{
		ErrorExit(-1, "listen(ListenSocket, SOMAXCONN) == -1");
	}
	std::cout << "[ListenSokcet] Listen At Port " << ServerPort << std::endl;
}

void WorkThread()
{
	DWORD byte_trans;
	ULONG_PTR completion_key;
	LPOVERLAPPED p_overlap;

	while (IsRunning)
	{
		//get completion
		BOOL result = GetQueuedCompletionStatus(
			IOCPHandle,
			&byte_trans,
			&completion_key,
			&p_overlap,
			INFINITE
		);

		//lost connect
		if (!result || byte_trans == 0)
		{
			PER_IO_CONTEXT* context = reinterpret_cast<PER_IO_CONTEXT*>(p_overlap);
			std::cout << "[ListenSokcet] Socket " << context->socket << " Disconnect" << std::endl;
			closesocket(context->socket);
			delete context;
			continue;
		}

		//receive message
		PER_IO_CONTEXT* context = reinterpret_cast<PER_IO_CONTEXT*>(p_overlap);
		if (context->ioType == IO_TYPE::IO_READ)
		{
			context->data[byte_trans] = '\0';
			HandleMessage(context->data, context->socket);

			//new post
			ZeroMemory(&context->overlapped, sizeof(OVERLAPPED));
			context->buffer.len = BUFFER_SIZE;
			context->buffer.buf = context->data;
			context->ioType = IO_TYPE::IO_READ;
			DWORD recvBytes = 0, flags = 0;
			WSARecv(context->socket, &context->buffer, 1, &recvBytes, &flags, &context->overlapped, nullptr);
		}
	}
}

void HandleMessage(const std::string& Message, SOCKET Socket)
{
	std::cout << "[" << Socket << "] : " << Message << std::endl;
}

int main(int argc, char* argv[])
{
	InitArg(argc, argv);
	InitServer();

	IOCPHandle = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
	const int threadCount = std::thread::hardware_concurrency();
	std::vector<std::thread> threads;
	for (int i = 0; i < threadCount; ++i)
	{
		threads.emplace_back(WorkThread);
	}

	while (IsRunning) 
	{
		sockaddr_in clientAddr{};
		int addrLen = sizeof(clientAddr);
		SOCKET clientSocket = accept(ListenSocket, (sockaddr*)&clientAddr, &addrLen);

		std::cout << "[ListenSocket] Socket " << clientSocket << " Connect" << std::endl;

		//bind IOCP
		CreateIoCompletionPort((HANDLE)clientSocket, IOCPHandle, 0, 0);

		//context
		PER_IO_CONTEXT* context = new PER_IO_CONTEXT();
		ZeroMemory(&context->overlapped, sizeof(OVERLAPPED));
		context->buffer.buf = context->data;
		context->buffer.len = BUFFER_SIZE;
		context->socket = clientSocket;
		context->ioType = IO_TYPE::IO_READ;

		DWORD recvBytes = 0;
		DWORD flags = 0;
		WSARecv(clientSocket, &context->buffer, 1, &recvBytes, &flags, &context->overlapped, nullptr);
	}

	closesocket(ListenSocket);
	WSACleanup();
	return 0;
}
